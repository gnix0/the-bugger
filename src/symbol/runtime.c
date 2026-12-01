#include "symbol/runtime.h"
#include "symbol/runtime_images.h"

#include <stdlib.h>

struct tb_symbol_runtime_guard {
    TbSymbolBudget_t              *account;
    TbSymbolPreparedFact_t        *fact;
    TbSymbolRuntimeImages_t       *images;
    TbSymbolRuntimeBinding_t       binding;
    uint64_t                       bytes;
    tb_symbol_runtime_context_fn   current;
    tb_symbol_runtime_authorize_fn authorize;
    void                          *context;
};

static bool same_context(TbSymbolRuntimeContext_t a, TbSymbolRuntimeContext_t b)
{
    return a.generation.session == b.generation.session && a.generation.stop == b.generation.stop &&
           a.generation.context == b.generation.context && a.process == b.process &&
           a.instance == b.instance && a.instance_revision == b.instance_revision &&
           a.mappings_revision == b.mappings_revision && a.target_revision == b.target_revision &&
           a.stopped && b.stopped;
}


static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.content == b.content && a.content_revision == b.content_revision &&
           a.slot == b.slot && a.backing.bytes == b.backing.bytes &&
           a.backing.key.device == b.backing.key.device && a.backing.key.inode == b.backing.key.inode;
}


TbSymbolOutcome_e tb_symbol_runtime_resolve(const TbSymbolPreparedFact_t *fact,
                                            TbSymbolRuntimeBinding_t      binding,
                                            TbSymbolRuntimeContext_t current, uint64_t bytes,
                                            TbSymbolRuntimeLocation_t *location)
{
    if (!location)
        return TB_SYMBOL_MALFORMED;

    TbSymbolPreparedView_t prepared;
    if (!tb_symbol_prepared_view(fact, &prepared) || !same_capture(prepared.capture, binding.capture) ||
        !same_context(binding.context, current))
        return TB_SYMBOL_STALE;
    if (!binding.correspondence || !binding.instance_evidence || !binding.mapping_evidence ||
        !current.generation.session || !current.process || !current.instance || !current.instance_revision ||
        !current.mappings_revision || !current.target_revision ||
        (binding.profile != TB_SYMBOL_MAPPING_REVIEWED && binding.profile != TB_SYMBOL_MAPPING_BACKEND) ||
        (binding.address_bytes != 4 && binding.address_bytes != 8) ||
        prepared.location.kind == TB_SYMBOL_PREPARE_RECORDED_SOURCE ||
        prepared.location.section != binding.section || !binding.bytes)
        return TB_SYMBOL_UNSUPPORTED;
    if (!bytes && prepared.location.kind != TB_SYMBOL_PREPARE_CODE)
        return TB_SYMBOL_UNSUPPORTED;
    if (prepared.action == TB_SYMBOL_PREPARE_WATCH &&
        (!prepared.location.bytes || bytes != prepared.location.bytes))
        return TB_SYMBOL_UNSUPPORTED;

    uint64_t extent  = bytes ? bytes : 1;
    uint64_t maximum = binding.address_bytes == 8 ? UINT64_MAX : UINT32_MAX;
    if (binding.artifact_begin > maximum || binding.runtime_begin > maximum ||
        binding.bytes - 1 > maximum - binding.artifact_begin ||
        binding.bytes - 1 > maximum - binding.runtime_begin ||
        prepared.location.address < binding.artifact_begin ||
        prepared.location.address - binding.artifact_begin >= binding.bytes)
        return TB_SYMBOL_UNSUPPORTED;

    uint64_t offset = prepared.location.address - binding.artifact_begin;
    if (extent > binding.bytes - offset)
        return TB_SYMBOL_UNSUPPORTED;

    *location = (TbSymbolRuntimeLocation_t) {
        .prepared = prepared,
        .binding  = binding,
        .address  = binding.runtime_begin + offset,
        .bytes    = bytes
    };

    return TB_SYMBOL_SUCCESS;
}


TbSymbolRuntimeGuard_t *tb_symbol_runtime_guard_create(TbSymbolBudget_t *prepared,
    TbSymbolRuntimeImages_t *images, TbSymbolPreparedFact_t *fact, TbSymbolRuntimeBinding_t binding,
    uint64_t bytes, tb_symbol_runtime_context_fn current, tb_symbol_runtime_authorize_fn authorize,
    void *context)
{
    if (!prepared || prepared != tb_symbol_prepared_account(fact) || !current || !authorize ||
        !tb_symbol_budget_reserve(prepared, sizeof(TbSymbolRuntimeGuard_t)))
        return NULL;

    TbSymbolRuntimeGuard_t *guard = calloc(1, sizeof(*guard));
    if (!guard || !tb_symbol_prepared_retain(fact)) {
        free(guard);
        (void)tb_symbol_budget_release(prepared, sizeof(*guard));
        return NULL;
    }
    if (!tb_symbol_runtime_images_retain(images, prepared)) {
        tb_symbol_prepared_release(fact);
        free(guard);
        (void)tb_symbol_budget_release(prepared, sizeof(*guard));
        return NULL;
    }
    *guard = (TbSymbolRuntimeGuard_t) {
        .account   = prepared,
        .fact      = fact,
        .images    = images,
        .binding   = binding,
        .bytes     = bytes,
        .current   = current,
        .authorize = authorize,
        .context   = context
    };

    return guard;
}


bool tb_symbol_runtime_guard_check(void *opaque)
{
    TbSymbolRuntimeGuard_t *guard = opaque;
    if (!guard)
        return false;

    TbSymbolRuntimeContext_t  current;
    TbSymbolRuntimeLocation_t location;
    if (!guard->current(guard->context, &guard->binding, &current) ||
        !tb_symbol_runtime_image_current(guard->images, &guard->binding, current))
        return false;

    current.instance          = guard->binding.context.instance;
    current.instance_revision = guard->binding.context.instance_revision;
    return tb_symbol_runtime_resolve(guard->fact, guard->binding, current, guard->bytes, &location) ==
               TB_SYMBOL_SUCCESS && guard->authorize(guard->context, &location);
}


void tb_symbol_runtime_guard_destroy(TbSymbolRuntimeGuard_t *guard)
{
    if (!guard)
        return;

    TbSymbolBudget_t *account = guard->account;
    tb_symbol_runtime_images_release(guard->images);
    tb_symbol_prepared_release(guard->fact);
    free(guard);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolRuntimeGuard_t));
}
