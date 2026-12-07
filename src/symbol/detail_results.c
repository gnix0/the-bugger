#include "symbol/detail_results.h"
#include "symbol/protocol.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned char          *payload;
    size_t                  bytes;
    size_t                 *sources;
    size_t                  source_bytes;
    size_t                  relations;
    size_t                  inline_offset;
    TbSymbolDetailView_t    view;
    TbSymbolEvidenceFact_t *fact;
    bool                    historical;
    bool                    hidden;
} DetailSnapshot_t;

typedef enum {
    DETAIL_WAIT,
    DETAIL_HEADER,
    DETAIL_SOURCES,
    DETAIL_RELATIONS,
    DETAIL_INLINE,
    DETAIL_EVIDENCE,
    DETAIL_PUBLISH
} DetailImport_e;

typedef struct {
    TbSymbolArtifactLease_t  *lease;
    TbSymbolArtifactCapture_t capture;
    TbSymbolRecordId_t        record;
    TbSymbolWorkIdentity_t    work;
    uint64_t                  process;
    unsigned char            *arguments;
    size_t                    argument_bytes;
    DetailSnapshot_t         *candidate;
    const unsigned char      *borrowed;
    size_t                    copied;
    size_t                    offset;
    size_t                    cursor;
    TbSymbolOutcome_e         outcome;
    TbSymbolOutcome_e         completion;
    TbSymbolEvidenceBuild_t  *evidence;
    TbSymbolEvidencePlan_t    evidence_plan;
    TbSymbolEvidenceClaim_t   claims[3];
    size_t                    claim_count;
    DetailImport_e            phase;
    bool                      received;
    bool                      released;
    bool                      cancel_sent;
    bool                      admitted;
    bool                      native_malformed;
    bool                      integrity_lost;
} DetailPending_t;

struct tb_symbol_detail_results {
    TbSymbolResultsConfig_t config;
    DetailPending_t        *pending;
    DetailSnapshot_t       *published;
    TbSymbolOutcome_e       outcome;
};

static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.revision == b.revision && a.content == b.content &&
           a.content_revision == b.content_revision && a.slot == b.slot &&
           a.backing.bytes == b.backing.bytes && a.backing.key.device == b.backing.key.device &&
           a.backing.key.inode == b.backing.key.inode;
}


static bool same_work(TbSymbolWorkIdentity_t a, TbSymbolWorkIdentity_t b)
{
    return a.request == b.request && a.consumer == b.consumer && a.revision == b.revision &&
           a.generation == b.generation;
}


static void *allocate(TbSymbolBudget_t *account, size_t bytes)
{
    if (!bytes || !tb_symbol_budget_reserve(account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(account, bytes);

    return result;
}


static void discard_snapshot(TbSymbolDetailResults_t *owner, DetailSnapshot_t *snapshot)
{
    if (!snapshot)
        return;

    tb_symbol_evidence_release(snapshot->fact);
    if (snapshot->payload) {
        free(snapshot->payload);
        (void)tb_symbol_budget_release(owner->config.frontend, snapshot->bytes);
    }
    if (snapshot->sources) {
        free(snapshot->sources);
        (void)tb_symbol_budget_release(owner->config.frontend, snapshot->source_bytes);
    }
    free(snapshot);
    (void)tb_symbol_budget_release(owner->config.frontend, sizeof(*snapshot));
}


static void discard_pending(TbSymbolDetailResults_t *owner)
{
    DetailPending_t *pending = owner->pending;
    tb_symbol_evidence_discard(pending->evidence);
    tb_symbol_artifact_lease_release(pending->lease);
    discard_snapshot(owner, pending->candidate);
    free(pending->arguments);
    (void)tb_symbol_budget_release(owner->config.construction, pending->argument_bytes);
    free(pending);
    (void)tb_symbol_budget_release(owner->config.construction, sizeof(*pending));
    owner->pending = NULL;
}


TbSymbolDetailResults_t *tb_symbol_detail_results_create(TbSymbolResultsConfig_t config)
{
    if (!config.helper || !config.artifacts || !config.evidence || !config.frontend || !config.construction ||
        !config.identities || !config.consumer)
        return NULL;

    TbSymbolBudget_t *parent = config.construction;
    for (unsigned i = 0; parent && parent != config.frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != config.frontend || config.construction == config.frontend)
        return NULL;

    TbSymbolDetailResults_t *owner = allocate(config.frontend, sizeof(*owner));
    if (owner) {
        owner->config  = config;
        owner->outcome = TB_SYMBOL_SUCCESS;
    }

    return owner;
}


TbSymbolOutcome_e tb_symbol_detail_results_request(TbSymbolDetailResults_t  *owner,
                                                   TbSymbolArtifactCapture_t capture,
                                                   TbSymbolRecordId_t record, TbSymbolMatchText_t recipe)
{
    if (!owner || !recipe.data || recipe.bytes < TB_SYMBOL_DISCOVERY_BUILD_BYTES ||
        recipe.bytes > TB_SYMBOL_FILE_WINDOW_BYTES - 40 || !tb_symbol_record_valid(&record) ||
        record.content_id != capture.content)
        return TB_SYMBOL_MALFORMED;
    if (owner->pending || owner->config.identities->request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolArtifactLease_t  *lease = tb_symbol_artifact_lease(owner->config.artifacts, capture.context);
    TbSymbolArtifactCapture_t current;
    if (!lease || !tb_symbol_artifact_lease_capture(lease, &current) || !same_capture(current, capture)) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_STALE;
    }
    DetailPending_t *pending = allocate(owner->config.construction, sizeof(*pending));
    if (!pending) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->lease          = lease;
    pending->capture        = capture;
    pending->record         = record;
    pending->candidate      = allocate(owner->config.frontend, sizeof(*pending->candidate));
    pending->argument_bytes = recipe.bytes + 40;
    pending->arguments      = allocate(owner->config.construction, pending->argument_bytes);
    owner->pending          = pending;
    if (!pending->candidate || !pending->arguments) {
        if (!pending->arguments)
            pending->argument_bytes = 0;
        discard_pending(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    uint64_t fields[] = {record.content_id, record.kind, record.section_index, record.unit_offset,
                         record.record_offset};
    for (size_t i = 0; i < 5; ++i)
        tb_symbol_protocol_put(pending->arguments + i * 8, fields[i], 8);
    memcpy(pending->arguments + 40, recipe.data, recipe.bytes);
    pending->work = (TbSymbolWorkIdentity_t) {
        .request    = ++owner->config.identities->request,
        .consumer   = owner->config.consumer,
        .revision   = capture.revision,
        .generation = capture.content_revision,
    };
    pending->process = tb_symbol_helper_process_generation(owner->config.helper);
    TbSymbolAdmission_e admission =
        tb_symbol_helper_submit(owner->config.helper, &(TbSymbolHelperRequest_t) {
                                                          .identity  = pending->work,
                                                          .operation = TB_SYMBOL_OPERATION_DISCOVERY_DETAILS,
                                                          .priority  = TB_SYMBOL_CONSTRUCTION,
                                                          .heavy     = true,
                                                          .arguments = pending->arguments,
                                                          .length    = pending->argument_bytes,
                                                      });
    if (admission != TB_SYMBOL_ADMITTED) {
        discard_pending(owner);
        return admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
                   ? TB_SYMBOL_RESOURCE_FAILURE
                   : TB_SYMBOL_OPERATIONAL_FAILURE;
    }
    pending->admitted = true;
    owner->outcome    = TB_SYMBOL_PENDING;

    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_detail_results_receive(TbSymbolDetailResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                                      TbSymbolHelperResult_t result)
{
    DetailPending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !identity || !same_work(*identity, pending->work))
        return false;
    if (pending->received)
        return true;
    if (result.worker_completed && (result.detail & TB_SYMBOL_DETAIL_DISCOVERY)) {
        pending->native_malformed = result.outcome == TB_SYMBOL_MALFORMED;
        pending->integrity_lost =
            (result.detail & UINT32_C(0xf00)) == ((uint32_t)TB_SYMBOL_FILE_CHANGED << 8U);
    }

    if (result.descriptor >= 0 || result.length > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_RESULT_BYTES ||
        (result.length && !result.payload) ||
        (result.outcome == TB_SYMBOL_SUCCESS && pending->outcome == TB_SYMBOL_PENDING &&
         (!result.worker_completed || result.length < TB_SYMBOL_DETAIL_HEADER))) {
        pending->completion = TB_SYMBOL_MALFORMED;
    } else if (result.outcome != TB_SYMBOL_SUCCESS || pending->outcome != TB_SYMBOL_PENDING) {
        pending->completion = result.outcome;
    } else {
        DetailSnapshot_t *snapshot = pending->candidate;
        if (!snapshot->payload) {
            snapshot->payload = allocate(owner->config.frontend, result.length);
            if (!snapshot->payload) {
                pending->completion = TB_SYMBOL_RESOURCE_FAILURE;
                pending->received   = true;
                return true;
            }
            snapshot->bytes   = result.length;
            pending->borrowed = result.payload;
            return false;
        }
        if (pending->copied != snapshot->bytes)
            return false;
        pending->borrowed   = NULL;
        pending->completion = TB_SYMBOL_SUCCESS;
    }
    pending->received = true;

    return true;
}


bool tb_symbol_detail_results_released(TbSymbolDetailResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                                       uint64_t generation)
{
    DetailPending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !identity || !pending->received || generation != pending->process ||
        !same_work(*identity, pending->work)) {
        return false;
    }

    pending->released = true;

    return true;
}


static TbSymbolMatchText_t packet(const DetailSnapshot_t *snapshot)
{
    return (TbSymbolMatchText_t) {
        .data  = snapshot->payload,
        .bytes = snapshot->bytes,
    };
}


static void import_header(TbSymbolDetailResults_t *owner, DetailPending_t *pending)
{
    DetailSnapshot_t *snapshot = pending->candidate;
    if (!tb_symbol_detail_header(packet(snapshot), &snapshot->view, &pending->offset) ||
        !same_capture(snapshot->view.capture, pending->capture) ||
        !tb_symbol_record_equal(&snapshot->view.record, &pending->record) ||
        snapshot->view.sources > SIZE_MAX / sizeof(*snapshot->sources)) {
        pending->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (snapshot->view.sources) {
        snapshot->source_bytes = snapshot->view.sources * sizeof(*snapshot->sources);
        snapshot->sources      = allocate(owner->config.frontend, snapshot->source_bytes);
        if (!snapshot->sources) {
            pending->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
    }
    pending->phase = DETAIL_SOURCES;
}


static void evidence_begin(TbSymbolDetailResults_t *owner, DetailPending_t *pending)
{
    const TbSymbolDetailView_t *view  = &pending->candidate->view;
    TbSymbolEvidenceClaim_t     claim = {
        .kind          = view->record.kind == TB_SYMBOL_RECORD_DIE ? TB_SYMBOL_CLAIM_DWARF_NAMES
                                                                   : TB_SYMBOL_CLAIM_ELF_SYMBOLS,
        .coverage      = view->name_status == TB_SYMBOL_DWARF_NAMES_PARTIAL ? TB_SYMBOL_CLAIM_PARTIAL
                                                                            : TB_SYMBOL_CLAIM_COMPLETE,
        .record        = view->record,
        .section       = view->record.section_index,
        .section_bytes = view->section_bytes,
        .selector      = pending->work.request,
    };
    pending->claims[0]   = claim;
    pending->claim_count = 1;
    if (view->record.kind == TB_SYMBOL_RECORD_DIE) {
        claim.kind                              = TB_SYMBOL_CLAIM_DWARF_SEMANTICS;
        claim.coverage                          = TB_SYMBOL_CLAIM_COMPLETE;
        pending->claims[pending->claim_count++] = claim;
        claim.kind                              = TB_SYMBOL_CLAIM_DWARF_SOURCE;
        claim.coverage = view->source_status == TB_SYMBOL_PROVENANCE_READY    ? TB_SYMBOL_CLAIM_COMPLETE
                         : view->source_status == TB_SYMBOL_PROVENANCE_ABSENT ? TB_SYMBOL_CLAIM_ABSENT
                         : view->source_status == TB_SYMBOL_PROVENANCE_UNSUPPORTED
                             ? TB_SYMBOL_CLAIM_UNSUPPORTED
                             : TB_SYMBOL_CLAIM_PARTIAL;
        pending->claims[pending->claim_count++] = claim;
    }
    TbSymbolOutcome_e outcome = tb_symbol_evidence_begin(owner->config.evidence,
                                                         (TbSymbolEvidenceRequest_t) {
                                                             .context            = pending->capture.context,
                                                             .request            = pending->work,
                                                             .process_generation = pending->process,
                                                             .claims             = pending->claims,
                                                             .claim_count        = pending->claim_count,
                                                         },
                                                         &pending->evidence_plan, &pending->evidence);
    if (outcome != TB_SYMBOL_SUCCESS)
        pending->outcome = outcome;
    else
        pending->phase = DETAIL_EVIDENCE;
}


TbSymbolOutcome_e tb_symbol_detail_results_step(TbSymbolDetailResults_t *owner)
{
    if (!owner)
        return TB_SYMBOL_MALFORMED;

    DetailPending_t *pending = owner->pending;
    if (!pending) {
        if (owner->published && !owner->published->historical &&
            !tb_symbol_evidence_current(owner->published->fact)) {
            owner->published->hidden = true;
            owner->outcome           = TB_SYMBOL_STALE;
        }
        return owner->outcome;
    }
    if (!tb_symbol_artifact_lease_current(pending->lease) && pending->outcome == TB_SYMBOL_PENDING)
        pending->outcome = TB_SYMBOL_STALE;
    if (pending->outcome != TB_SYMBOL_PENDING) {
        if (pending->admitted && !pending->released) {
            if (!pending->cancel_sent) {
                (void)tb_symbol_helper_cancel(owner->config.helper, pending->work);
                pending->cancel_sent = true;
            }
            return TB_SYMBOL_PENDING;
        }
        owner->outcome = pending->outcome;
        discard_pending(owner);
        return owner->outcome;
    }
    if (pending->borrowed) {
        size_t bytes = pending->candidate->bytes - pending->copied;
        if (bytes > 2048)
            bytes = 2048;
        memcpy(pending->candidate->payload + pending->copied, pending->borrowed + pending->copied, bytes);
        pending->copied += bytes;
        return TB_SYMBOL_PENDING;
    }
    if (!pending->received || !pending->released)
        return TB_SYMBOL_PENDING;
    if (pending->completion != TB_SYMBOL_SUCCESS) {
        if (pending->integrity_lost)
            (void)tb_symbol_artifact_withdraw(owner->config.artifacts, pending->capture.content);
        if (pending->native_malformed && owner->published &&
            owner->published->view.capture.context == pending->capture.context &&
            tb_symbol_record_equal(&owner->published->view.record, &pending->record)) {
            owner->published->hidden = true;
            (void)tb_symbol_evidence_withdraw(owner->published->fact);
        }
        pending->outcome = pending->completion;
        return TB_SYMBOL_PENDING;
    }

    DetailSnapshot_t *snapshot = pending->candidate;
    switch (pending->phase) {
    case DETAIL_WAIT:
        pending->phase = DETAIL_HEADER;
        break;
    case DETAIL_HEADER:
        import_header(owner, pending);
        break;
    case DETAIL_SOURCES:
        if (pending->cursor == snapshot->view.sources) {
            snapshot->relations = pending->offset;
            pending->cursor     = 0;
            pending->phase      = DETAIL_RELATIONS;
        } else {
            TbSymbolDetailSource_t source;
            size_t                 offset = pending->offset;
            if (!tb_symbol_detail_source(packet(snapshot), &pending->offset, &source) ||
                source.owner.content_id != pending->capture.content) {
                pending->outcome = TB_SYMBOL_MALFORMED;
            } else {
                snapshot->sources[pending->cursor++] = offset;
            }
        }
        break;
    case DETAIL_RELATIONS:
        if (pending->cursor == snapshot->view.relationships) {
            snapshot->inline_offset = pending->offset;
            pending->cursor         = 0;
            pending->phase          = DETAIL_INLINE;
        } else {
            TbSymbolDetailRelation_t relation;
            if (!tb_symbol_detail_relation(packet(snapshot), &pending->offset, &relation) ||
                relation.source.content_id != pending->capture.content) {
                pending->outcome = TB_SYMBOL_MALFORMED;
            } else {
                ++pending->cursor;
            }
        }
        break;
    case DETAIL_INLINE:
        if (pending->cursor == snapshot->view.inline_instances) {
            if (pending->offset != snapshot->bytes)
                pending->outcome = TB_SYMBOL_MALFORMED;
            else
                evidence_begin(owner, pending);
        } else {
            TbSymbolDetailInline_t instance;
            if (!tb_symbol_detail_inline(packet(snapshot), &pending->offset, &instance) ||
                instance.record.content_id != pending->capture.content) {
                pending->outcome = TB_SYMBOL_MALFORMED;
            } else {
                ++pending->cursor;
            }
        }
        break;
    case DETAIL_EVIDENCE: {
        TbSymbolOutcome_e outcome = tb_symbol_evidence_step(pending->evidence, 256);
        if (outcome == TB_SYMBOL_PENDING)
            break;
        outcome =
            tb_symbol_evidence_finish(pending->evidence, pending->evidence_plan, outcome, &snapshot->fact);
        pending->evidence = NULL;
        if (outcome != TB_SYMBOL_SUCCESS)
            pending->outcome = outcome;
        else
            pending->phase = DETAIL_PUBLISH;
        break;
    }
    case DETAIL_PUBLISH:
        if (!tb_symbol_evidence_current(snapshot->fact)) {
            pending->outcome = TB_SYMBOL_STALE;
            break;
        }
        discard_snapshot(owner, owner->published);
        owner->published   = snapshot;
        pending->candidate = NULL;
        discard_pending(owner);
        owner->outcome = TB_SYMBOL_SUCCESS;
        return TB_SYMBOL_SUCCESS;
    }

    return TB_SYMBOL_PENDING;
}


void tb_symbol_detail_results_cancel(TbSymbolDetailResults_t *owner)
{
    if (owner && owner->pending)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
}


void tb_symbol_detail_results_close(TbSymbolDetailResults_t *owner, uint64_t context)
{
    if (!owner)
        return;

    if (owner->pending && owner->pending->capture.context == context)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
    DetailSnapshot_t *snapshot = owner->published;
    if (snapshot && snapshot->view.capture.context == context && !snapshot->historical) {
        if (!snapshot->hidden && tb_symbol_evidence_current(snapshot->fact))
            snapshot->historical = true;
        else
            snapshot->hidden = true;
        tb_symbol_evidence_release(snapshot->fact);
        snapshot->fact = NULL;
    }
}


void tb_symbol_detail_results_withdraw(TbSymbolDetailResults_t *owner, uint64_t context)
{
    if (!owner)
        return;

    if (owner->pending && owner->pending->capture.context == context)
        owner->pending->outcome = TB_SYMBOL_MALFORMED;
    if (owner->published && owner->published->view.capture.context == context) {
        owner->published->hidden = true;
        (void)tb_symbol_evidence_withdraw(owner->published->fact);
    }
}


static bool visible(const TbSymbolDetailResults_t *owner)
{
    const DetailSnapshot_t *snapshot = owner ? owner->published : NULL;

    return snapshot && !snapshot->hidden &&
           (snapshot->historical || tb_symbol_evidence_current(snapshot->fact));
}


bool tb_symbol_detail_results_view(const TbSymbolDetailResults_t *owner, TbSymbolDetailView_t *view,
                                   bool *historical)
{
    if (!view || !historical || !visible(owner))
        return false;

    *view       = owner->published->view;
    *historical = owner->published->historical;

    return true;
}


TbSymbolEvidenceFact_t *tb_symbol_detail_results_support(const TbSymbolDetailResults_t *owner)
{
    if (!owner || !owner->published || owner->published->hidden || owner->published->historical ||
        !tb_symbol_evidence_current(owner->published->fact) ||
        !tb_symbol_evidence_retain(owner->published->fact))
        return NULL;

    return owner->published->fact;
}


bool tb_symbol_detail_results_source(const TbSymbolDetailResults_t *owner, size_t ordinal,
                                     TbSymbolDetailSource_t *source)
{
    if (!source || !visible(owner) || ordinal >= owner->published->view.sources)
        return false;

    size_t offset = owner->published->sources[ordinal];

    return tb_symbol_detail_source(packet(owner->published), &offset, source);
}


bool tb_symbol_detail_results_relation(const TbSymbolDetailResults_t *owner, size_t ordinal,
                                       TbSymbolDetailRelation_t *relation)
{
    if (!relation || !visible(owner) || ordinal >= owner->published->view.relationships ||
        ordinal > (SIZE_MAX - owner->published->relations) / TB_SYMBOL_DETAIL_RELATION_BYTES) {
        return false;
    }

    size_t offset = owner->published->relations + ordinal * TB_SYMBOL_DETAIL_RELATION_BYTES;

    return tb_symbol_detail_relation(packet(owner->published), &offset, relation);
}


bool tb_symbol_detail_results_inline(const TbSymbolDetailResults_t *owner, size_t ordinal,
                                     TbSymbolDetailInline_t *instance)
{
    if (!instance || !visible(owner) || ordinal >= owner->published->view.inline_instances ||
        ordinal > (SIZE_MAX - owner->published->inline_offset) / TB_SYMBOL_DETAIL_INLINE_BYTES) {
        return false;
    }
    size_t offset = owner->published->inline_offset + ordinal * TB_SYMBOL_DETAIL_INLINE_BYTES;

    return tb_symbol_detail_inline(packet(owner->published), &offset, instance);
}


bool tb_symbol_detail_results_destroy(TbSymbolDetailResults_t *owner)
{
    if (!owner)
        return true;
    if (owner->pending)
        return false;

    discard_snapshot(owner, owner->published);
    TbSymbolBudget_t *account = owner->config.frontend;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(*owner));

    return true;
}
