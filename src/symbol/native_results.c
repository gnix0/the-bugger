#include "symbol/native_results.h"
#include "symbol/protocol.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    TbSymbolArtifactLease_t       *lease;
    TbSymbolNativeBindRequest_t    request;
    TbSymbolNativeContext_t        context;
    TbSymbolWorkIdentity_t         work;
    uint64_t                      process;
    unsigned char                *arguments;
    size_t                        argument_bytes;
    unsigned char                *payload;
    size_t                        payload_bytes;
    size_t                        copied;
    TbSymbolNativeImageView_t     *rows;
    size_t                        row_bytes;
    TbSymbolOutcome_e             outcome;
    TbSymbolOutcome_e             completion;
    bool                          receiving;
    bool                          received;
    bool                          released;
    bool                          cancelled;
    bool                          backing_changed;
} NativePending_t;

struct tb_symbol_native_results {
    TbSymbolNativeResultsConfig_t config;
    NativePending_t             *pending;
    TbSymbolOutcome_e            outcome;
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


static bool same_context(TbSymbolNativeContext_t a, TbSymbolNativeContext_t b)
{
    return a.pid == b.pid && a.qualification == b.qualification &&
           a.current.generation.session == b.current.generation.session &&
           a.current.generation.stop == b.current.generation.stop &&
           a.current.generation.context == b.current.generation.context &&
           a.current.process == b.current.process && a.current.stopped == b.current.stopped &&
           a.current.mappings_revision == b.current.mappings_revision &&
           a.current.target_revision == b.current.target_revision;
}


static void discard(TbSymbolNativeResults_t *owner)
{
    NativePending_t *pending = owner->pending;
    if (!pending)
        return;

    tb_symbol_artifact_lease_release(pending->lease);
    free(pending->arguments);
    free(pending->payload);
    free(pending->rows);
    TbSymbolBudget_t *account = owner->config.operation.construction;
    if (pending->argument_bytes)
        (void)tb_symbol_budget_release(account, pending->argument_bytes);
    if (pending->payload_bytes)
        (void)tb_symbol_budget_release(account, pending->payload_bytes);
    if (pending->row_bytes)
        (void)tb_symbol_budget_release(account, pending->row_bytes);
    free(pending);
    (void)tb_symbol_budget_release(account, sizeof(NativePending_t));
    owner->pending = NULL;
}


TbSymbolNativeResults_t *tb_symbol_native_results_create(TbSymbolNativeResultsConfig_t config)
{
    const TbSymbolResultsConfig_t *operation = &config.operation;
    if (!config.profiles || !config.root || !*config.root || !config.root_key.inode ||
        !operation->frontend || !operation->construction || !operation->helper || !operation->artifacts ||
        !operation->identities || !operation->consumer)
        return NULL;

    TbSymbolBudget_t *parent = operation->construction;
    for (unsigned i = 0; parent && parent != operation->frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != operation->frontend || operation->construction == operation->frontend ||
        !tb_symbol_budget_reserve(operation->frontend, sizeof(TbSymbolNativeResults_t)))
        return NULL;

    TbSymbolNativeResults_t *owner = calloc(1, sizeof(*owner));
    if (!owner) {
        (void)tb_symbol_budget_release(operation->frontend, sizeof(*owner));
        return NULL;
    }
    owner->config = config;
    owner->outcome = TB_SYMBOL_SUCCESS;
    return owner;
}


TbSymbolOutcome_e tb_symbol_native_results_request(TbSymbolNativeResults_t *owner,
    TbSymbolNativeBindRequest_t request)
{
    if (!owner || !request.section || !request.capture.context)
        return TB_SYMBOL_MALFORMED;
    if (owner->pending || owner->config.operation.identities->request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolNativeContext_t context;
    if (!tb_symbol_native_profiles_context(owner->config.profiles, &context))
        return TB_SYMBOL_UNSUPPORTED;
    TbSymbolArtifactInfo_t info;
    if (!tb_symbol_artifact_info(owner->config.operation.artifacts, request.capture.context, &info) ||
        info.state != TB_SYMBOL_ARTIFACT_RETAINED || info.content != request.capture.content ||
        info.content_revision != request.capture.content_revision)
        return TB_SYMBOL_STALE;

    TbSymbolArtifactLease_t *lease =
        tb_symbol_artifact_lease(owner->config.operation.artifacts, request.capture.context);
    if (!lease)
        return TB_SYMBOL_RESOURCE_FAILURE;
    TbSymbolArtifactCapture_t capture;
    if (!tb_symbol_artifact_lease_capture(lease, &capture) || !same_capture(capture, request.capture)) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_STALE;
    }
    TbSymbolBudget_t *account = owner->config.operation.construction;
    size_t root_bytes = strnlen(owner->config.root, 4096);
    if (!root_bytes || root_bytes == 4096 ||
        !tb_symbol_budget_reserve(account, sizeof(NativePending_t))) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    NativePending_t *pending = calloc(1, sizeof(*pending));
    if (!pending) {
        tb_symbol_artifact_lease_release(lease);
        (void)tb_symbol_budget_release(account, sizeof(*pending));
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->lease = lease;
    pending->request = request;
    pending->context = context;
    owner->pending = pending;
    size_t argument_bytes = 68 + root_bytes + 1;
    if (!tb_symbol_budget_reserve(account, argument_bytes)) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->argument_bytes = argument_bytes;
    pending->arguments = calloc(1, argument_bytes);
    if (!pending->arguments) {
        discard(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    uint64_t values[] = {
        capture.backing.bytes, capture.slot, owner->config.root_key.device, owner->config.root_key.inode,
        capture.backing.key.device, capture.backing.key.inode, (uint64_t)context.pid, request.section
    };
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i)
        tb_symbol_protocol_put(pending->arguments + i * 8, values[i], 8);
    tb_symbol_protocol_put(pending->arguments + 64, root_bytes + 1, 4);
    memcpy(pending->arguments + 68, owner->config.root, root_bytes + 1);
    pending->work = (TbSymbolWorkIdentity_t) {
        .request    = ++owner->config.operation.identities->request,
        .consumer   = owner->config.operation.consumer,
        .revision   = capture.revision,
        .generation = capture.content_revision
    };
    pending->process = tb_symbol_helper_process_generation(owner->config.operation.helper);
    TbSymbolAdmission_e admission = tb_symbol_helper_submit(owner->config.operation.helper,
        &(TbSymbolHelperRequest_t) {
            .identity  = pending->work,
            .operation = TB_SYMBOL_OPERATION_NATIVE_IMAGE,
            .priority  = TB_SYMBOL_CONSTRUCTION,
            .heavy     = true,
            .arguments = pending->arguments,
            .length    = argument_bytes
        });
    if (admission != TB_SYMBOL_ADMITTED) {
        discard(owner);
        return admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
            ? TB_SYMBOL_RESOURCE_FAILURE : TB_SYMBOL_OPERATIONAL_FAILURE;
    }
    owner->outcome = TB_SYMBOL_PENDING;
    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_native_results_receive(TbSymbolNativeResults_t *owner, const TbSymbolWorkIdentity_t *work,
    TbSymbolHelperResult_t result)
{
    NativePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !work || !same_work(pending->work, *work))
        return false;
    if (pending->received)
        return true;

    if (!pending->receiving) {
        pending->completion = result.outcome;
        pending->backing_changed = result.worker_completed && result.outcome != TB_SYMBOL_SUCCESS &&
            result.detail == TB_SYMBOL_DETAIL_NATIVE_BACKING_CHANGED;
        if (result.descriptor >= 0 || (result.length && !result.payload) ||
            (result.outcome == TB_SYMBOL_SUCCESS &&
             (!result.worker_completed || result.length < TB_SYMBOL_NATIVE_INVENTORY_HEADER +
                TB_SYMBOL_NATIVE_IMAGE_RECEIPT ||
              result.length > TB_SYMBOL_NATIVE_INVENTORY_HEADER +
                TB_SYMBOL_RUNTIME_SECTIONS * TB_SYMBOL_NATIVE_IMAGE_RECEIPT ||
              (result.length - TB_SYMBOL_NATIVE_INVENTORY_HEADER) % TB_SYMBOL_NATIVE_IMAGE_RECEIPT))) {
            pending->completion = TB_SYMBOL_MALFORMED;
        } else if (result.outcome == TB_SYMBOL_SUCCESS) {
            TbSymbolBudget_t *account = owner->config.operation.construction;
            if (!tb_symbol_budget_reserve(account, result.length))
                pending->completion = TB_SYMBOL_RESOURCE_FAILURE;
            else {
                pending->payload = malloc(result.length);
                if (!pending->payload) {
                    (void)tb_symbol_budget_release(account, result.length);
                    pending->completion = TB_SYMBOL_RESOURCE_FAILURE;
                } else
                    pending->payload_bytes = result.length;
            }
        }
        pending->receiving = true;
    }
    if (pending->completion != TB_SYMBOL_SUCCESS) {
        if (pending->backing_changed) {
            (void)tb_symbol_artifact_withdraw(owner->config.operation.artifacts,
                pending->request.capture.content);
            tb_symbol_native_profiles_close(owner->config.profiles, pending->request.capture.context);
        }
        pending->received = true;
        return true;
    }
    if (!result.worker_completed || result.outcome != TB_SYMBOL_SUCCESS || result.descriptor >= 0 ||
        !result.payload || result.length != pending->payload_bytes ||
        pending->copied > pending->payload_bytes) {
        pending->completion = TB_SYMBOL_MALFORMED;
        pending->received = true;
        return true;
    }

    size_t count = pending->payload_bytes - pending->copied;
    if (count > 2048)
        count = 2048;
    memcpy(pending->payload + pending->copied, result.payload + pending->copied, count);
    pending->copied += count;
    pending->received = pending->copied == pending->payload_bytes;
    return pending->received;
}


bool tb_symbol_native_results_released(TbSymbolNativeResults_t *owner, const TbSymbolWorkIdentity_t *work,
    uint64_t generation)
{
    NativePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !work || !pending->received || !same_work(pending->work, *work) ||
        generation != pending->process)
        return false;
    pending->released = true;
    return true;
}


TbSymbolOutcome_e tb_symbol_native_results_step(TbSymbolNativeResults_t *owner)
{
    if (!owner)
        return TB_SYMBOL_MALFORMED;
    NativePending_t *pending = owner->pending;
    if (!pending)
        return owner->outcome;

    TbSymbolNativeContext_t current;
    if (pending->outcome == TB_SYMBOL_PENDING &&
        (!tb_symbol_artifact_lease_current(pending->lease) ||
         !tb_symbol_native_profiles_context(owner->config.profiles, &current) ||
         !same_context(pending->context, current)))
        pending->outcome = TB_SYMBOL_STALE;
    if (pending->outcome != TB_SYMBOL_PENDING) {
        if (!pending->released) {
            if (!pending->cancelled) {
                (void)tb_symbol_helper_cancel(owner->config.operation.helper, pending->work);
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
        owner->outcome = pending->completion;
        discard(owner);
        return owner->outcome;
    }

    size_t capacity = (pending->payload_bytes - TB_SYMBOL_NATIVE_INVENTORY_HEADER) /
        TB_SYMBOL_NATIVE_IMAGE_RECEIPT;
    if (!capacity || capacity > TB_SYMBOL_RUNTIME_SECTIONS ||
        capacity > SIZE_MAX / sizeof(TbSymbolNativeImageView_t)) {
        owner->outcome = TB_SYMBOL_MALFORMED;
        discard(owner);
        return owner->outcome;
    }
    size_t bytes = capacity * sizeof(TbSymbolNativeImageView_t);
    TbSymbolBudget_t *account = owner->config.operation.construction;
    if (!tb_symbol_budget_reserve(account, bytes)) {
        owner->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        discard(owner);
        return owner->outcome;
    }
    pending->row_bytes = bytes;
    pending->rows = calloc(capacity, sizeof(TbSymbolNativeImageView_t));
    if (!pending->rows) {
        owner->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        discard(owner);
        return owner->outcome;
    }
    TbSymbolNativeImageInventory_t inventory = {
        .entries  = pending->rows,
        .capacity = capacity
    };
    if (!tb_symbol_native_inventory_decode(pending->payload, pending->payload_bytes, &inventory))
        owner->outcome = TB_SYMBOL_MALFORMED;
    else {
        bool selected = false;
        for (size_t i = 0; i < inventory.count; ++i)
            selected = selected || inventory.entries[i].section == pending->request.section;
        owner->outcome = selected ? tb_symbol_native_profiles_publish(owner->config.profiles,
            (TbSymbolNativeProfileCandidate_t) {
                .capture   = pending->request.capture,
                .context   = pending->context,
                .inventory = inventory
            }) : TB_SYMBOL_MALFORMED;
    }
    discard(owner);
    return owner->outcome;
}


void tb_symbol_native_results_cancel(TbSymbolNativeResults_t *owner)
{
    if (owner && owner->pending)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
}


void tb_symbol_native_results_close(TbSymbolNativeResults_t *owner, uint64_t context)
{
    if (owner && owner->pending && owner->pending->request.capture.context == context)
        tb_symbol_native_results_cancel(owner);
}


bool tb_symbol_native_results_busy(const TbSymbolNativeResults_t *owner)
{
    return owner && owner->pending;
}


bool tb_symbol_native_results_destroy(TbSymbolNativeResults_t *owner)
{
    if (!owner)
        return true;
    if (owner->pending)
        return false;
    TbSymbolBudget_t *account = owner->config.operation.frontend;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolNativeResults_t));
    return true;
}
