#include "symbol/prepare_results.h"
#include "symbol/record_prepare.h"
#include "symbol/protocol.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    TbSymbolArtifactLease_t    *lease;
    TbSymbolArtifactCapture_t   capture;
    TbSymbolRecordId_t          record;
    TbSymbolPrepareAction_e     action;
    TbSymbolWorkIdentity_t      work;
    uint64_t                    process;
    unsigned char              *arguments;
    size_t                      argument_bytes;
    unsigned char               payload[TB_SYMBOL_SCALAR_PREPARATION_BYTES];
    TbSymbolRecordPreparation_t view;
    TbSymbolScalarDescription_t scalar;
    size_t                      payload_bytes;
    size_t                      claim_count;
    TbSymbolEvidenceBuild_t    *build;
    TbSymbolEvidencePlan_t      plan;
    TbSymbolEvidenceClaim_t   claims[2 + TB_SYMBOL_SCALAR_TYPES];
    TbSymbolOutcome_e           outcome;
    TbSymbolOutcome_e           completion;
    bool                        received;
    bool                        released;
    bool                        cancelled;
    bool                        decoded;
    bool                        malformed;
    bool                        integrity_lost;
} PreparePending_t;

struct tb_symbol_prepare_results {
    TbSymbolResultsConfig_t config;
    TbSymbolPrepared_t     *prepared;
    PreparePending_t       *pending;
    TbSymbolPreparedFact_t *published;
    TbSymbolEvidenceFact_t *support;
    uint64_t                published_context;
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
           a.content_revision == b.content_revision && a.slot == b.slot &&
           a.backing.bytes == b.backing.bytes && a.backing.key.device == b.backing.key.device &&
           a.backing.key.inode == b.backing.key.inode;
}


static void discard(TbSymbolPrepareResults_t *owner)
{
    PreparePending_t *pending = owner->pending;
    if (!pending)
        return;

    tb_symbol_evidence_discard(pending->build);
    tb_symbol_artifact_lease_release(pending->lease);
    free(pending->arguments);
    (void)tb_symbol_budget_release(owner->config.construction, pending->argument_bytes);
    free(pending);
    (void)tb_symbol_budget_release(owner->config.construction, sizeof(PreparePending_t));
    owner->pending = NULL;
}


TbSymbolPrepareResults_t *tb_symbol_prepare_results_create(TbSymbolResultsConfig_t config,
                                                           TbSymbolPrepared_t     *prepared)
{
    if (!prepared || !config.frontend || !config.construction || !config.helper || !config.artifacts ||
        !config.evidence || !config.identities || !config.consumer)
        return NULL;

    TbSymbolBudget_t *parent = config.construction;
    for (unsigned i = 0; parent && parent != config.frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != config.frontend || config.construction == config.frontend ||
        !tb_symbol_budget_reserve(config.frontend, sizeof(TbSymbolPrepareResults_t)))
        return NULL;

    TbSymbolPrepareResults_t *owner = calloc(1, sizeof(*owner));
    if (!owner) {
        (void)tb_symbol_budget_release(config.frontend, sizeof(*owner));
        return NULL;
    }
    owner->config   = config;
    owner->prepared = prepared;
    owner->outcome  = TB_SYMBOL_SUCCESS;

    return owner;
}


TbSymbolOutcome_e tb_symbol_prepare_results_request(TbSymbolPrepareResults_t *owner,
                                                    TbSymbolArtifactCapture_t capture,
                                                    TbSymbolRecordId_t record, TbSymbolMatchText_t recipe,
                                                    TbSymbolPrepareAction_e action)
{
    if (!owner || !recipe.data || recipe.bytes < TB_SYMBOL_DISCOVERY_BUILD_BYTES ||
        recipe.bytes > TB_SYMBOL_FILE_WINDOW_BYTES - 40 || !tb_symbol_record_valid(&record) ||
        record.content_id != capture.content || action <= TB_SYMBOL_PREPARE_SOURCE ||
        action > TB_SYMBOL_PREPARE_MEMORY)
        return TB_SYMBOL_MALFORMED;
    if (owner->pending || owner->config.identities->request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolArtifactLease_t  *lease = tb_symbol_artifact_lease(owner->config.artifacts, capture.context);
    TbSymbolArtifactCapture_t current;
    if (!lease || !tb_symbol_artifact_lease_capture(lease, &current) || !same_capture(current, capture)) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_STALE;
    }
    if (!tb_symbol_budget_reserve(owner->config.construction, sizeof(PreparePending_t))) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    PreparePending_t *pending = calloc(1, sizeof(*pending));
    if (!pending) {
        tb_symbol_artifact_lease_release(lease);
        (void)tb_symbol_budget_release(owner->config.construction, sizeof(*pending));
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->lease   = lease;
    pending->capture = capture;
    pending->record  = record;
    pending->action  = action;
    owner->pending   = pending;
    size_t bytes     = recipe.bytes + 40;
    if (!tb_symbol_budget_reserve(owner->config.construction, bytes)) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->argument_bytes = bytes;
    pending->arguments      = malloc(bytes);
    if (!pending->arguments) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    uint64_t coordinates[] = {record.content_id, record.kind, record.section_index, record.unit_offset,
                              record.record_offset};
    for (size_t i = 0; i < 5; ++i)
        tb_symbol_protocol_put(pending->arguments + i * 8, coordinates[i], 8);
    memcpy(pending->arguments + 40, recipe.data, recipe.bytes);
    pending->work                 = (TbSymbolWorkIdentity_t) {
        .request    = ++owner->config.identities->request,
        .consumer   = owner->config.consumer,
        .revision   = capture.revision,
        .generation = capture.content_revision
    };
    pending->process              = tb_symbol_helper_process_generation(owner->config.helper);
    TbSymbolAdmission_e admission = tb_symbol_helper_submit(
        owner->config.helper, &(TbSymbolHelperRequest_t) {
            .identity  = pending->work,
            .operation = action == TB_SYMBOL_PREPARE_WATCH ? TB_SYMBOL_OPERATION_SCALAR_PREPARE
                                                           : TB_SYMBOL_OPERATION_RECORD_PREPARE,
            .priority  = TB_SYMBOL_CONSTRUCTION,
            .heavy     = true,
            .arguments = pending->arguments,
            .length    = pending->argument_bytes
        });
    if (admission != TB_SYMBOL_ADMITTED) {
        discard(owner);
        return admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
                   ? TB_SYMBOL_RESOURCE_FAILURE
                   : TB_SYMBOL_OPERATIONAL_FAILURE;
    }
    owner->outcome = TB_SYMBOL_PENDING;

    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_prepare_results_receive(TbSymbolPrepareResults_t *owner, const TbSymbolWorkIdentity_t *work,
                                       TbSymbolHelperResult_t result)
{
    PreparePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !work || !same_work(*work, pending->work))
        return false;
    if (pending->received)
        return true;

    pending->completion     = result.outcome;
    pending->malformed      = result.worker_completed && result.outcome == TB_SYMBOL_MALFORMED &&
                              (result.detail & TB_SYMBOL_DETAIL_DISCOVERY);
    pending->integrity_lost = result.worker_completed && (result.detail & TB_SYMBOL_DETAIL_DISCOVERY) &&
                              (result.detail & UINT32_C(0xf00)) == ((uint32_t)TB_SYMBOL_FILE_CHANGED << 8U);
    if (result.descriptor >= 0 || (result.length && !result.payload) ||
        (result.outcome == TB_SYMBOL_SUCCESS &&
         (!result.worker_completed ||
          (result.length != TB_SYMBOL_PREPARATION_BYTES && result.length != sizeof(pending->payload)) ||
          (result.length != TB_SYMBOL_PREPARATION_BYTES && pending->action != TB_SYMBOL_PREPARE_WATCH)))) {
        pending->completion = TB_SYMBOL_MALFORMED;
    } else if (result.outcome == TB_SYMBOL_SUCCESS) {
        memcpy(pending->payload, result.payload, result.length);
        pending->payload_bytes = result.length;
    }
    pending->received = true;

    return true;
}


bool tb_symbol_prepare_results_released(TbSymbolPrepareResults_t *owner, const TbSymbolWorkIdentity_t *work,
                                        uint64_t generation)
{
    PreparePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !work || !pending->received || !same_work(*work, pending->work) ||
        generation != pending->process)
        return false;

    pending->released = true;
    return true;
}


TbSymbolOutcome_e tb_symbol_prepare_results_step(TbSymbolPrepareResults_t *owner)
{
    if (!owner)
        return TB_SYMBOL_MALFORMED;
    PreparePending_t *pending = owner->pending;
    if (!pending)
        return owner->outcome;
    if (!tb_symbol_artifact_lease_current(pending->lease) && pending->outcome == TB_SYMBOL_PENDING)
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
    if (!pending->released || !pending->received)
        return TB_SYMBOL_PENDING;
    if (pending->completion != TB_SYMBOL_SUCCESS) {
        if (pending->integrity_lost)
            (void)tb_symbol_artifact_withdraw(owner->config.artifacts, pending->capture.content);
        TbSymbolPreparedView_t published;
        if (pending->malformed && owner->published_context == pending->capture.context &&
            tb_symbol_prepared_view(owner->published, &published) &&
            tb_symbol_record_equal(&published.location.record, &pending->record))
            (void)tb_symbol_evidence_withdraw(owner->support);
        pending->outcome = pending->completion;
        return TB_SYMBOL_PENDING;
    }

    if (!pending->decoded) {
        TbSymbolMatchText_t packet = {
            .data  = pending->payload,
            .bytes = pending->payload_bytes
        };
        bool decoded = pending->payload_bytes == TB_SYMBOL_PREPARATION_BYTES
                           ? tb_symbol_record_preparation_decode(packet, &pending->view)
                           : tb_symbol_scalar_preparation_decode(packet, &pending->view, &pending->scalar);
        if (!decoded ||
            !same_capture(pending->view.capture, pending->capture) ||
            !tb_symbol_record_equal(&pending->view.location.record, &pending->record)) {
            pending->outcome = TB_SYMBOL_MALFORMED;
            return TB_SYMBOL_PENDING;
        }
        pending->claims[0] = (TbSymbolEvidenceClaim_t) {
            .kind          = TB_SYMBOL_CLAIM_LOCATION,
            .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
            .record        = pending->record,
            .section       = pending->record.section_index,
            .section_bytes = pending->view.metadata_bytes,
            .selector      = pending->view.location.kind
        };
        if (pending->view.indexed) {
            pending->claims[1] = (TbSymbolEvidenceClaim_t) {
                .kind          = TB_SYMBOL_CLAIM_ADDRESS_TABLE,
                .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
                .section       = pending->view.address_section,
                .offset        = pending->view.address_offset,
                .length        = pending->view.address_bytes,
                .section_bytes = pending->view.address_section_bytes
            };
        }
        pending->claim_count = pending->view.indexed ? 2 : 1;
        for (size_t i = 0; i < pending->scalar.count; ++i) {
            TbSymbolRecordId_t record = pending->scalar.records[i];
            pending->claims[pending->claim_count++] = (TbSymbolEvidenceClaim_t) {
                .kind          = TB_SYMBOL_CLAIM_SCALAR,
                .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
                .record        = record,
                .section       = record.section_index,
                .offset        = record.record_offset,
                .length        = 1,
                .section_bytes = pending->scalar.section_bytes[i]
            };
        }
        pending->outcome =
            tb_symbol_evidence_begin(owner->config.evidence,
                                     (TbSymbolEvidenceRequest_t) {
                                         .context            = pending->capture.context,
                                         .request            = pending->work,
                                         .process_generation = pending->process,
                                         .claims             = pending->claims,
                                         .claim_count        = pending->claim_count
                                     },
                                     &pending->plan, &pending->build);
        pending->decoded = true;
        if (pending->outcome == TB_SYMBOL_SUCCESS)
            pending->outcome = TB_SYMBOL_PENDING;
        return TB_SYMBOL_PENDING;
    }

    TbSymbolOutcome_e outcome = tb_symbol_evidence_step(pending->build, 256);
    if (outcome == TB_SYMBOL_PENDING)
        return outcome;
    TbSymbolEvidenceFact_t *support = NULL;
    outcome        = tb_symbol_evidence_finish(pending->build, pending->plan, outcome, &support);
    pending->build = NULL;
    TbSymbolPreparedFact_t *candidate = NULL;
    if (outcome == TB_SYMBOL_SUCCESS)
        outcome = tb_symbol_prepared_publish(owner->prepared,
                                             (TbSymbolPreparedRequest_t) {
                                                 .location = pending->view.location,
                                                 .action   = pending->action,
                                                 .support  = support,
                                                 .scalar   = pending->scalar.count
                                                     ? &pending->scalar.schema : NULL
                                             },
                                             &candidate);
    if (outcome != TB_SYMBOL_SUCCESS) {
        tb_symbol_evidence_release(support);
        pending->outcome = outcome;
        return TB_SYMBOL_PENDING;
    }

    tb_symbol_prepared_release(owner->published);
    tb_symbol_evidence_release(owner->support);
    owner->published         = candidate;
    owner->support           = support;
    owner->published_context = pending->capture.context;
    owner->outcome           = TB_SYMBOL_SUCCESS;
    discard(owner);

    return TB_SYMBOL_SUCCESS;
}


void tb_symbol_prepare_results_cancel(TbSymbolPrepareResults_t *owner)
{
    if (owner && owner->pending)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
}


void tb_symbol_prepare_results_close(TbSymbolPrepareResults_t *owner, uint64_t context)
{
    if (!owner)
        return;
    if (owner->pending && owner->pending->capture.context == context)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
    if (owner->published_context == context) {
        tb_symbol_prepared_release(owner->published);
        tb_symbol_evidence_release(owner->support);
        owner->published         = NULL;
        owner->support           = NULL;
        owner->published_context = 0;
    }
}


void tb_symbol_prepare_results_withdraw(TbSymbolPrepareResults_t *owner, uint64_t context)
{
    if (owner && owner->published_context == context)
        (void)tb_symbol_evidence_withdraw(owner->support);

    tb_symbol_prepare_results_close(owner, context);
}


TbSymbolPreparedFact_t *tb_symbol_prepare_results_fact(const TbSymbolPrepareResults_t *owner)
{
    TbSymbolPreparedView_t view;
    if (!owner || !tb_symbol_prepared_view(owner->published, &view) ||
        !tb_symbol_prepared_retain(owner->published))
        return NULL;

    return owner->published;
}


bool tb_symbol_prepare_results_busy(const TbSymbolPrepareResults_t *owner)
{
    return owner && owner->pending;
}


bool tb_symbol_prepare_results_destroy(TbSymbolPrepareResults_t *owner)
{
    if (!owner)
        return true;
    if (owner->pending)
        return false;

    TbSymbolBudget_t *account = owner->config.frontend;
    tb_symbol_prepared_release(owner->published);
    tb_symbol_evidence_release(owner->support);
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolPrepareResults_t));

    return true;
}
