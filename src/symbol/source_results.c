#include "symbol/source_results.h"
#include "symbol/protocol.h"

#include <stdlib.h>
#include <string.h>

typedef struct source_set {
    struct source_set       *next;
    TbSymbolBudget_t        *account;
    TbSymbolPreparedFact_t  *source;
    TbSymbolEvidenceFact_t  *support;
    TbSymbolPreparedFact_t  *facts[TB_SYMBOL_SOURCE_COMPILED_LIMIT];
    size_t                   count;
    uint64_t                 requested_line;
    uint64_t                 line;
    uint64_t                 context;
} SourceSet_t;

typedef struct {
    TbSymbolArtifactLease_t      *lease;
    TbSymbolArtifactCapture_t     capture;
    TbSymbolWorkIdentity_t        work;
    uint64_t                     process;
    SourceSet_t                 *candidate;
    TbSymbolPreparedView_t        source;
    unsigned char               *arguments;
    size_t                       argument_bytes;
    unsigned char               *payload;
    size_t                       payload_capacity;
    size_t                       payload_bytes;
    TbSymbolCompiledLocation_t   rows[TB_SYMBOL_SOURCE_COMPILED_LIMIT];
    TbSymbolSourceLocationsView_t view;
    TbSymbolEvidenceClaim_t       claims[3];
    size_t                       claim_count;
    TbSymbolEvidenceFact_t       *dependency;
    TbSymbolEvidenceFact_t       *row_support;
    TbSymbolEvidenceBuild_t      *build;
    TbSymbolEvidencePlan_t        plan;
    TbSymbolOutcome_e             outcome;
    TbSymbolOutcome_e             completion;
    bool                         received;
    bool                         released;
    bool                         cancelled;
    bool                         decoded;
    bool                         malformed;
    bool                         integrity_lost;
} SourcePending_t;

struct tb_symbol_source_results {
    TbSymbolResultsConfig_t config;
    TbSymbolPrepared_t     *prepared;
    SourcePending_t        *pending;
    SourceSet_t            *published;
    SourceSet_t            *retired;
    TbSymbolOutcome_e       outcome;
};

static bool same_work(TbSymbolWorkIdentity_t a, TbSymbolWorkIdentity_t b)
{
    return a.request == b.request && a.consumer == b.consumer && a.revision == b.revision &&
        a.generation == b.generation;
}


static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.revision == b.revision && a.content == b.content &&
        a.content_revision == b.content_revision && a.slot == b.slot && a.backing.bytes == b.backing.bytes &&
        a.backing.key.device == b.backing.key.device && a.backing.key.inode == b.backing.key.inode;
}


static void retire(TbSymbolSourceResults_t *owner, SourceSet_t *set)
{
    if (set) {
        set->next = owner->retired;
        owner->retired = set;
    }
}


static void collect(TbSymbolSourceResults_t *owner)
{
    SourceSet_t *set = owner->retired;
    if (!set)
        return;
    if (set->count) {
        tb_symbol_prepared_release(set->facts[--set->count]);
        return;
    }

    owner->retired = set->next;
    tb_symbol_prepared_release(set->source);
    tb_symbol_evidence_release(set->support);
    TbSymbolBudget_t *account = set->account;
    free(set);
    (void)tb_symbol_budget_release(account, sizeof(SourceSet_t));
}


static void discard(TbSymbolSourceResults_t *owner)
{
    SourcePending_t *pending = owner->pending;
    if (!pending)
        return;

    tb_symbol_evidence_discard(pending->build);
    tb_symbol_evidence_release(pending->dependency);
    tb_symbol_evidence_release(pending->row_support);
    tb_symbol_artifact_lease_release(pending->lease);
    retire(owner, pending->candidate);
    free(pending->arguments);
    free(pending->payload);
    (void)tb_symbol_budget_release(owner->config.construction, pending->argument_bytes);
    (void)tb_symbol_budget_release(owner->config.construction, pending->payload_capacity);
    free(pending);
    (void)tb_symbol_budget_release(owner->config.construction, sizeof(SourcePending_t));
    owner->pending = NULL;
}


TbSymbolSourceResults_t *tb_symbol_source_results_create(TbSymbolResultsConfig_t config,
    TbSymbolPrepared_t *prepared)
{
    if (!prepared || !config.frontend || !config.construction || !config.helper || !config.artifacts ||
        !config.evidence || !config.identities || !config.consumer)
        return NULL;

    TbSymbolBudget_t *parent = config.construction;
    for (unsigned i = 0; parent && parent != config.frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != config.frontend || config.construction == config.frontend ||
        !tb_symbol_budget_reserve(config.frontend, sizeof(TbSymbolSourceResults_t)))
        return NULL;

    TbSymbolSourceResults_t *owner = calloc(1, sizeof(*owner));
    if (!owner) {
        (void)tb_symbol_budget_release(config.frontend, sizeof(*owner));
        return NULL;
    }
    owner->config = config;
    owner->prepared = prepared;
    owner->outcome = TB_SYMBOL_SUCCESS;
    return owner;
}


TbSymbolOutcome_e tb_symbol_source_results_request(TbSymbolSourceResults_t *owner,
    TbSymbolSourceResultsRequest_t request)
{
    TbSymbolPreparedView_t source;
    if (!owner || !tb_symbol_prepared_view(request.source, &source) ||
        source.action != TB_SYMBOL_PREPARE_SOURCE)
        return TB_SYMBOL_STALE;
    TbSymbolSourceLocationsEnvelope_t envelope = {
        .source   = source.location,
        .line     = request.line,
        .capacity = request.capacity,
        .recipe   = request.recipe
    };
    size_t bytes = tb_symbol_source_request_size(envelope);
    if (!bytes)
        return TB_SYMBOL_UNSUPPORTED;
    if (owner->pending || owner->retired || owner->config.identities->request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolArtifactLease_t *lease =
        tb_symbol_artifact_lease(owner->config.artifacts, source.capture.context);
    TbSymbolArtifactCapture_t current;
    if (!lease || !tb_symbol_artifact_lease_capture(lease, &current) ||
        !same_capture(current, source.capture)) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_STALE;
    }
    if (!tb_symbol_budget_reserve(owner->config.construction, sizeof(SourcePending_t))) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    SourcePending_t *pending = calloc(1, sizeof(*pending));
    if (!pending) {
        tb_symbol_artifact_lease_release(lease);
        (void)tb_symbol_budget_release(owner->config.construction, sizeof(*pending));
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    owner->pending = pending;
    pending->lease = lease;
    pending->capture = source.capture;
    pending->source = source;
    TbSymbolBudget_t *account = tb_symbol_prepared_account(request.source);
    if (!account || !tb_symbol_budget_reserve(account, sizeof(SourceSet_t))) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->candidate = calloc(1, sizeof(SourceSet_t));
    if (!pending->candidate) {
        (void)tb_symbol_budget_release(account, sizeof(SourceSet_t));
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->candidate->account = account;
    if (!tb_symbol_prepared_retain(request.source)) {
        discard(owner);
        return TB_SYMBOL_STALE;
    }
    pending->candidate->source = request.source;
    pending->candidate->context = source.capture.context;
    pending->candidate->requested_line = request.line;
    pending->dependency = tb_symbol_prepared_support(request.source);
    if (!pending->dependency) {
        discard(owner);
        return TB_SYMBOL_STALE;
    }
    size_t payload = TB_SYMBOL_SOURCE_RESULT_BYTES + strlen(source.location.path) + 1 +
        request.capacity * TB_SYMBOL_SOURCE_ROW_BYTES;
    if (!tb_symbol_budget_reserve(owner->config.construction, bytes)) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->argument_bytes = bytes;
    pending->arguments = malloc(bytes);
    if (!tb_symbol_budget_reserve(owner->config.construction, payload)) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->payload_capacity = payload;
    pending->payload = malloc(payload);
    if (!pending->arguments || !pending->payload) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    if (!tb_symbol_source_request_encode(envelope, pending->arguments, bytes)) {
        discard(owner);
        return TB_SYMBOL_MALFORMED;
    }
    pending->work = (TbSymbolWorkIdentity_t) {
        .request    = ++owner->config.identities->request,
        .consumer   = owner->config.consumer,
        .revision   = source.capture.revision,
        .generation = source.capture.content_revision
    };
    pending->process = tb_symbol_helper_process_generation(owner->config.helper);
    TbSymbolAdmission_e admission = tb_symbol_helper_submit(owner->config.helper, &(TbSymbolHelperRequest_t) {
        .identity  = pending->work,
        .operation = TB_SYMBOL_OPERATION_SOURCE_LOCATIONS,
        .priority  = TB_SYMBOL_CONSTRUCTION,
        .heavy     = true,
        .arguments = pending->arguments,
        .length    = pending->argument_bytes
    });
    if (admission != TB_SYMBOL_ADMITTED) {
        discard(owner);
        return admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
            ? TB_SYMBOL_RESOURCE_FAILURE : TB_SYMBOL_OPERATIONAL_FAILURE;
    }
    owner->outcome = TB_SYMBOL_PENDING;
    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_source_results_receive(TbSymbolSourceResults_t *owner, const TbSymbolWorkIdentity_t *work,
    TbSymbolHelperResult_t result)
{
    SourcePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !work || !same_work(*work, pending->work))
        return false;
    if (pending->received)
        return true;

    pending->completion = result.outcome;
    pending->malformed = result.worker_completed && result.outcome == TB_SYMBOL_MALFORMED &&
        (result.detail & TB_SYMBOL_DETAIL_DISCOVERY);
    pending->integrity_lost = result.worker_completed && (result.detail & TB_SYMBOL_DETAIL_DISCOVERY) &&
        (result.detail & UINT32_C(0xf00)) == ((uint32_t)TB_SYMBOL_FILE_CHANGED << 8U);
    if (result.descriptor >= 0 || (result.length && !result.payload) ||
        (result.outcome == TB_SYMBOL_SUCCESS && (!result.worker_completed ||
            result.length < TB_SYMBOL_SOURCE_RESULT_BYTES || result.length > pending->payload_capacity))) {
        pending->completion = TB_SYMBOL_MALFORMED;
    } else if (result.outcome == TB_SYMBOL_SUCCESS) {
        memcpy(pending->payload, result.payload, result.length);
        pending->payload_bytes = result.length;
    }
    pending->received = true;
    return true;
}


bool tb_symbol_source_results_released(TbSymbolSourceResults_t *owner, const TbSymbolWorkIdentity_t *work,
    uint64_t generation)
{
    SourcePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !work || !pending->received || !same_work(*work, pending->work) ||
        generation != pending->process)
        return false;
    pending->released = true;
    return true;
}


static bool decode(TbSymbolSourceResults_t *owner)
{
    SourcePending_t *pending = owner->pending;
    if (!tb_symbol_source_result_decode((TbSymbolMatchText_t) {
            .data  = pending->payload,
            .bytes = pending->payload_bytes
        }, pending->rows, TB_SYMBOL_SOURCE_COMPILED_LIMIT, &pending->view) ||
        !same_capture(pending->capture, pending->view.capture) ||
        !tb_symbol_record_equal(&pending->source.location.record, &pending->view.source.record) ||
        !tb_symbol_record_equal(&pending->source.location.source_record,
            &pending->view.source.source_record) ||
        pending->source.location.source_derivation != pending->view.source.source_derivation ||
        pending->source.location.line != pending->view.source.line ||
        strcmp(pending->source.location.path, pending->view.source.path) != 0 ||
        pending->candidate->requested_line != pending->view.requested_line)
        return false;

    TbSymbolSourceLocationsView_t view = pending->view;
    pending->claims[0] = (TbSymbolEvidenceClaim_t) {
        .kind          = TB_SYMBOL_CLAIM_LOCATION,
        .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
        .record        = view.source.record,
        .section       = view.source.record.section_index,
        .section_bytes = view.record_section_bytes,
        .selector      = TB_SYMBOL_PREPARE_CODE
    };
    pending->claims[1] = (TbSymbolEvidenceClaim_t) {
        .kind          = TB_SYMBOL_CLAIM_DWARF_SOURCE,
        .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
        .record        = view.source.source_record,
        .section       = view.source.source_record.section_index,
        .section_bytes = view.source_section_bytes
    };
    pending->claims[2] = (TbSymbolEvidenceClaim_t) {
        .kind          = TB_SYMBOL_CLAIM_COMPILED_LINE,
        .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
        .section       = view.line_section,
        .offset        = view.line_offset,
        .length        = view.line_bytes,
        .section_bytes = view.line_section_bytes
    };
    pending->claim_count = 3;
    pending->outcome = tb_symbol_evidence_begin(owner->config.evidence, (TbSymbolEvidenceRequest_t) {
        .context            = pending->capture.context,
        .request            = pending->work,
        .process_generation = pending->process,
        .claims             = pending->claims,
        .claim_count        = pending->claim_count,
        .dependencies       = &pending->dependency,
        .dependency_count   = 1
    }, &pending->plan, &pending->build);
    if (pending->outcome == TB_SYMBOL_SUCCESS)
        pending->outcome = TB_SYMBOL_PENDING;
    pending->candidate->line = view.line;
    pending->decoded = true;
    return true;
}


TbSymbolOutcome_e tb_symbol_source_results_step(TbSymbolSourceResults_t *owner)
{
    if (!owner)
        return TB_SYMBOL_MALFORMED;
    collect(owner);
    SourcePending_t *pending = owner->pending;
    if (!pending)
        return owner->outcome;
    TbSymbolPreparedView_t source;
    if ((!tb_symbol_artifact_lease_current(pending->lease) ||
         !tb_symbol_prepared_view(pending->candidate->source, &source)) &&
        pending->outcome == TB_SYMBOL_PENDING)
        pending->outcome = TB_SYMBOL_STALE;
    if (pending->outcome != TB_SYMBOL_PENDING) {
        if (!pending->released) {
            if (!pending->cancelled) {
                (void)tb_symbol_helper_cancel(owner->config.helper, pending->work);
                pending->cancelled = true;
            }
            return TB_SYMBOL_PENDING;
        }
        owner->outcome = pending->outcome;
        discard(owner);
        return owner->outcome;
    }
    if (!pending->received || !pending->released)
        return TB_SYMBOL_PENDING;
    if (pending->completion != TB_SYMBOL_SUCCESS) {
        if (pending->integrity_lost)
            (void)tb_symbol_artifact_withdraw(owner->config.artifacts, pending->capture.content);
        TbSymbolPreparedView_t previous;
        if (pending->malformed && owner->published &&
            tb_symbol_prepared_view(owner->published->source, &previous) &&
            previous.capture.context == pending->capture.context &&
            tb_symbol_record_equal(&previous.location.record, &pending->source.location.record))
            (void)tb_symbol_evidence_withdraw(owner->published->support);
        pending->outcome = pending->completion;
        return TB_SYMBOL_PENDING;
    }
    if (!pending->decoded) {
        if (!decode(owner))
            pending->outcome = TB_SYMBOL_MALFORMED;
        return TB_SYMBOL_PENDING;
    }
    if (!pending->candidate->support) {
        TbSymbolOutcome_e outcome = tb_symbol_evidence_step(pending->build, 256);
        if (outcome == TB_SYMBOL_PENDING)
            return outcome;
        pending->outcome = tb_symbol_evidence_finish(pending->build, pending->plan, outcome,
            &pending->candidate->support);
        pending->build = NULL;
        if (pending->outcome == TB_SYMBOL_SUCCESS)
            pending->outcome = TB_SYMBOL_PENDING;
        return TB_SYMBOL_PENDING;
    }
    if (pending->candidate->count < pending->view.count) {
        size_t i = pending->candidate->count;
        if (!pending->row_support) {
            if (!pending->build) {
                /* Each row has two direct claims, with the complete validated
                 * program and original Source evidence as shared dependencies.
                 * This preserves the existing per-build claim limit at 256. */
                pending->claims[1] = (TbSymbolEvidenceClaim_t) {
                    .kind          = TB_SYMBOL_CLAIM_COMPILED_LINE,
                    .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
                    .record        = pending->source.location.record,
                    .section       = pending->source.location.record.section_index,
                    .section_bytes = pending->view.record_section_bytes,
                    .selector      = pending->view.locations[i].row
                };
                pending->outcome = tb_symbol_evidence_begin(owner->config.evidence,
                    (TbSymbolEvidenceRequest_t) {
                        .context            = pending->capture.context,
                        .request            = pending->work,
                        .process_generation = pending->process,
                        .claims             = pending->claims,
                        .claim_count        = 2,
                        .dependencies       = &pending->candidate->support,
                        .dependency_count   = 1
                    }, &pending->plan, &pending->build);
                if (pending->outcome == TB_SYMBOL_SUCCESS)
                    pending->outcome = TB_SYMBOL_PENDING;
            } else {
                TbSymbolOutcome_e outcome = tb_symbol_evidence_step(pending->build, 256);
                if (outcome == TB_SYMBOL_PENDING)
                    return outcome;
                pending->outcome = tb_symbol_evidence_finish(pending->build, pending->plan, outcome,
                    &pending->row_support);
                pending->build = NULL;
                if (pending->outcome == TB_SYMBOL_SUCCESS)
                    pending->outcome = TB_SYMBOL_PENDING;
            }
            return TB_SYMBOL_PENDING;
        }
        TbSymbolPreparedLocation_t location = pending->source.location;
        location.kind = TB_SYMBOL_PREPARE_CODE;
        location.section = pending->view.locations[i].section;
        location.address = pending->view.locations[i].address;
        location.line = pending->view.line;
        location.source_row = pending->view.locations[i].row;
        location.operation_index = pending->view.locations[i].operation;
        TbSymbolOutcome_e outcome = tb_symbol_prepared_publish(owner->prepared, (TbSymbolPreparedRequest_t) {
            .location = location,
            .action   = TB_SYMBOL_PREPARE_BREAKPOINT,
            .support  = pending->row_support
        }, &pending->candidate->facts[i]);
        tb_symbol_evidence_release(pending->row_support);
        pending->row_support = NULL;
        if (outcome == TB_SYMBOL_SUCCESS)
            ++pending->candidate->count;
        else
            pending->outcome = outcome;
        return TB_SYMBOL_PENDING;
    }

    retire(owner, owner->published);
    owner->published = pending->candidate;
    pending->candidate = NULL;
    owner->outcome = TB_SYMBOL_SUCCESS;
    discard(owner);
    return TB_SYMBOL_SUCCESS;
}


void tb_symbol_source_results_cancel(TbSymbolSourceResults_t *owner)
{
    if (owner && owner->pending)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
}


void tb_symbol_source_results_close(TbSymbolSourceResults_t *owner, uint64_t context)
{
    if (!owner)
        return;
    if (owner->pending && owner->pending->capture.context == context)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
    if (owner->published && owner->published->context == context) {
        retire(owner, owner->published);
        owner->published = NULL;
    }
}


bool tb_symbol_source_results_facts(const TbSymbolSourceResults_t *owner,
    const TbSymbolPreparedView_t *source,
    uint64_t line, TbSymbolPreparedFact_t **facts, size_t capacity, size_t *count, uint64_t *proposed_line)
{
    TbSymbolPreparedView_t captured;
    const SourceSet_t *set = owner ? owner->published : NULL;
    if (!set || !source || !facts || !count || !proposed_line || set->count > capacity ||
        line != set->requested_line || !tb_symbol_prepared_view(set->source, &captured) ||
        captured.identity != source->identity || !same_capture(captured.capture, source->capture) ||
        source->action != TB_SYMBOL_PREPARE_SOURCE || !source->location.path ||
        !tb_symbol_record_equal(&captured.location.record, &source->location.record) ||
        !tb_symbol_record_equal(&captured.location.source_record, &source->location.source_record) ||
        captured.location.source_derivation != source->location.source_derivation ||
        captured.location.line != source->location.line ||
        strcmp(captured.location.path, source->location.path) != 0 ||
        !tb_symbol_evidence_current(set->support))
        return false;

    for (size_t i = 0; i < set->count; ++i) {
        TbSymbolPreparedView_t view;
        if (!tb_symbol_prepared_view(set->facts[i], &view))
            return false;
    }
    for (size_t i = 0; i < set->count; ++i)
        facts[i] = set->facts[i];
    *count = set->count;
    *proposed_line = set->line;
    return true;
}


bool tb_symbol_source_results_busy(const TbSymbolSourceResults_t *owner)
{
    return owner && owner->pending;
}


bool tb_symbol_source_results_destroy(TbSymbolSourceResults_t *owner)
{
    if (!owner)
        return true;
    if (owner->published) {
        retire(owner, owner->published);
        owner->published = NULL;
    }
    collect(owner);
    if (owner->pending || owner->retired)
        return false;

    TbSymbolBudget_t *account = owner->config.frontend;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolSourceResults_t));
    return true;
}
