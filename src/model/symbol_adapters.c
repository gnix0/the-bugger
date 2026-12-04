#include "model/symbol_adapters.h"

static bool current(void *user, const TbSymbolRuntimeBinding_t *binding, TbSymbolRuntimeContext_t *context)
{
    return tb_symbol_native_profiles_current(tb_symbol_browser_native_profiles(user), binding, context);
}


static bool resolve(void *user, const TbSymbolPreparedView_t *selection, TbSymbolNativeResolved_t *resolved)
{
    return tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(user), selection, resolved);
}


static bool scalar_profile(const TbSymbolScalarSchema_t *schema)
{
    if (!schema || !tb_symbol_scalar_schema(schema) || schema->byte_order != TB_SYMBOL_LITTLE_ENDIAN)
        return false;

    switch (schema->kind) {
    case TB_SYMBOL_SCALAR_UNSIGNED:
    case TB_SYMBOL_SCALAR_SIGNED:
    case TB_SYMBOL_SCALAR_ENUM:
        return schema->bytes == 1 || schema->bytes == 2 || schema->bytes == 4 || schema->bytes == 8;
    case TB_SYMBOL_SCALAR_BOOLEAN:
        return schema->bytes == 1;
    case TB_SYMBOL_SCALAR_POINTER:
        return schema->bytes == 8;
    case TB_SYMBOL_SCALAR_BINARY32:
        return schema->bytes == 4;
    case TB_SYMBOL_SCALAR_BINARY64:
        return schema->bytes == 8;
    case TB_SYMBOL_SCALAR_NONE:
        return false;
    }
    return false;
}


static bool watch_prepare(void *user, const TbSymbolPreparedView_t *selection,
    TbNativeWatchOperation_e operation, TbNativeWatchProof_t *proof)
{
    TbSymbolNativeResolved_t resolved;
    if (!selection || !proof || selection->action != TB_SYMBOL_PREPARE_WATCH ||
        selection->location.kind != TB_SYMBOL_PREPARE_DATA || !scalar_profile(selection->scalar) ||
        selection->location.bytes != selection->scalar->bytes ||
        operation < TB_NATIVE_WATCH_READ || operation > TB_NATIVE_WATCH_VERIFY ||
        !resolve(user, selection, &resolved) || !resolved.section.readable ||
        (operation == TB_NATIVE_WATCH_WRITE &&
         (!resolved.section.writable || selection->scalar->read_only)))
        return false;

    *proof = (TbNativeWatchProof_t) {
        .images           = resolved.images,
        .binding          = resolved.binding,
        .current          = resolved.current,
        .representation   = resolved.representation,
        .octets           = true,
        .twos_complement  = true,
        .ieee_binary32    = true,
        .ieee_binary64    = true,
        .ordinary_pointer = true
    };
    return true;
}


static bool complete_range(const TbSymbolRuntimeLocation_t *location, TbSymbolNativeResolved_t resolved)
{
    if (!location->bytes || location->binding.receipt != resolved.binding.receipt ||
        location->binding.section != resolved.binding.section ||
        location->address < resolved.binding.runtime_begin ||
        !tb_symbol_range(location->address - resolved.binding.runtime_begin, location->bytes,
                         resolved.binding.bytes) ||
        location->prepared.location.address < resolved.binding.artifact_begin)
        return false;

    uint64_t address;
    return tb_symbol_add(resolved.binding.runtime_begin,
        location->prepared.location.address - resolved.binding.artifact_begin, &address) &&
        address == location->address;
}


static bool watch_authorize(void *user, const TbSymbolRuntimeLocation_t *location,
    TbNativeWatchOperation_e operation, uint64_t representation)
{
    if (!location || location->prepared.action != TB_SYMBOL_PREPARE_WATCH ||
        !scalar_profile(location->prepared.scalar) || location->bytes != location->prepared.scalar->bytes)
        return false;

    TbNativeWatchProof_t proof;
    TbSymbolNativeResolved_t resolved;
    return watch_prepare(user, &location->prepared, operation, &proof) &&
           proof.representation == representation && resolve(user, &location->prepared, &resolved) &&
           complete_range(location, resolved);
}


static bool memory_prepare(void *user, const TbSymbolPreparedView_t *selection, TbMemoryNativeProof_t *proof)
{
    TbSymbolNativeResolved_t resolved;
    if (!selection || !proof || selection->action != TB_SYMBOL_PREPARE_MEMORY ||
        selection->location.kind != TB_SYMBOL_PREPARE_DATA || !resolve(user, selection, &resolved) ||
        !resolved.section.readable)
        return false;

    *proof = (TbMemoryNativeProof_t) {
        .images  = resolved.images,
        .binding = resolved.binding,
        .current = resolved.current
    };
    return true;
}


static bool code_prepare(void *user, const TbSymbolPreparedView_t *selection, TbNativeCodeProof_t *proof)
{
    TbSymbolNativeResolved_t resolved;
    if (!selection || !proof || selection->action != TB_SYMBOL_PREPARE_DISASSEMBLY ||
        selection->location.kind != TB_SYMBOL_PREPARE_CODE || !resolve(user, selection, &resolved) ||
        !resolved.section.executable_section || !resolved.section.executable_mapping ||
        !resolved.section.readable)
        return false;

    *proof = (TbNativeCodeProof_t) {
        .images  = resolved.images,
        .binding = resolved.binding,
        .profile = resolved.representation
    };
    return true;
}


static bool code_authorize(void *user, const TbSymbolRuntimeLocation_t *location)
{
    if (!location || location->bytes > 256)
        return false;
    TbNativeCodeProof_t proof;
    TbSymbolNativeResolved_t resolved;
    return code_prepare(user, &location->prepared, &proof) &&
           resolve(user, &location->prepared, &resolved) && complete_range(location, resolved);
}


static bool break_prepare(void *user, const TbSymbolPreparedView_t *selection, TbNativeBreakProof_t *proof)
{
    TbSymbolNativeResolved_t resolved;
    if (!selection || !proof || selection->action != TB_SYMBOL_PREPARE_BREAKPOINT ||
        selection->location.kind != TB_SYMBOL_PREPARE_CODE || !resolve(user, selection, &resolved) ||
        !resolved.section.executable_section || !resolved.section.executable_mapping)
        return false;

    *proof = (TbNativeBreakProof_t) {
        .images           = resolved.images,
        .binding          = resolved.binding,
        .current          = resolved.current,
        .profile          = resolved.representation,
        .loader_qualified = true
    };
    return true;
}


static bool break_source(void *user, const TbSymbolPreparedView_t *source, uint64_t line,
    TbSymbolPreparedFact_t **facts, size_t capacity, size_t *count, uint64_t *proposed_line)
{
    return tb_symbol_browser_compiled_source(user, source, line, facts, capacity, count, proposed_line);
}


TbNativeWatchAdapter_t tb_symbol_native_watch_adapter(TbSymbolBrowser_t *browser)
{
    return (TbNativeWatchAdapter_t) {
        .prepare   = watch_prepare,
        .current   = current,
        .authorize = watch_authorize,
        .user      = browser
    };
}


TbMemoryNativeAdapter_t tb_symbol_native_memory_adapter(TbSymbolBrowser_t *browser)
{
    return (TbMemoryNativeAdapter_t) {
        .prepare = memory_prepare,
        .current = current,
        .user    = browser
    };
}


TbNativeCodeAdapter_t tb_symbol_native_code_adapter(TbSymbolBrowser_t *browser)
{
    return (TbNativeCodeAdapter_t) {
        .prepare   = code_prepare,
        .current   = current,
        .authorize = code_authorize,
        .context   = browser
    };
}


TbNativeBreakAdapter_t tb_symbol_native_break_adapter(TbSymbolBrowser_t *browser)
{
    return (TbNativeBreakAdapter_t) {
        .prepare = break_prepare,
        .source  = break_source,
        .current = current,
        .context = browser
    };
}
