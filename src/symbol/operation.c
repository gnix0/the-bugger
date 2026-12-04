#include "symbol/operation.h"
#include "symbol/equal.h"
#include "symbol/symbols.h"
#include "symbol/companion_receipt.h"
#include "symbol/catalog_plan.h"
#include "symbol/native_image.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef enum {
    OPERATION_HEADER,
    OPERATION_LAYOUT,
    OPERATION_STRINGS,
    OPERATION_NAMESPACE_INIT,
    OPERATION_NAMESPACE,
    OPERATION_ACQUIRE_INIT,
    OPERATION_ACQUIRE,
    OPERATION_LEFT,
    OPERATION_RIGHT,
    OPERATION_COMPARE_INIT,
    OPERATION_COMPARE,
    OPERATION_REMOVE_FILE,
    OPERATION_REMOVE_NAMESPACE,
    OPERATION_DISCARD_EMPTY,
    OPERATION_ELF_OPEN,
    OPERATION_ELF_INIT,
    OPERATION_ELF_SECTIONS,
    OPERATION_ELF_SYMBOLS,
    OPERATION_COMPANION,
    OPERATION_CATALOG_PLAN,
    OPERATION_BACKING_READ,
    OPERATION_BACKING_COPY,
    OPERATION_NATIVE_IMAGE,
    OPERATION_NATIVE_SERIALIZE,
    OPERATION_DONE
} OperationPhase_e;

struct tb_symbol_operation {
    TbSymbolBudget_t       *storage;
    TbSymbolBudget_t       *decoder;
    const unsigned char    *arguments;
    size_t                  length;
    uint64_t                words[9];
    uint32_t                string_lengths[2];
    const char             *strings[2];
    size_t                  cursor;
    size_t                  string_offset;
    uint64_t                accumulator;
    unsigned                field_bytes;
    unsigned                field;
    unsigned                word_count;
    unsigned                string_count;
    unsigned                string_index;
    uint32_t                code;
    OperationPhase_e        phase;
    TbSymbolOutcome_e       outcome;
    uint64_t                progress;
    uint64_t                backend_progress;
    TbSymbolStorageKey_t    namespace_key;
    TbSymbolStorageInfo_t   files[2];
    uint64_t                slots[2];
    uint64_t                bytes;

    TbSymbolStorage_t       *namespace;
    TbSymbolAcquire_t       *acquisition;
    TbSymbolEquality_t      *comparison;
    TbSymbolSections_t      *sections;
    TbSymbolSymbols_t       *symbols;
    TbSymbolCompanionScan_t *companion;
    TbSymbolCatalogPlan_t   *catalog_plan;
    TbSymbolFile_t          *reader;
    TbSymbolNativeImage_t   *native_image;
    size_t                  metadata_copied;
    TbSymbolDiscoveryWork_t *discovery;
    TbSymbolDiscovery_t     *discovery_owner;

    unsigned char          *metadata_result;
    size_t                  metadata_bytes;
    union {
        unsigned char result[56];
        unsigned char usage[88];
    } reply;
    size_t                  result_length;
    int                     descriptors[2];
    int                     system_error;
    uint32_t                detail;
    uint64_t                record_index;
};

TbSymbolOperation_t *tb_symbol_operation_create(uint32_t operation, const unsigned char *arguments,
                                               size_t length, TbSymbolOperationBudgets_t budgets)
{
    TbSymbolBudget_t *storage = budgets.control;
    if (!tb_symbol_protocol_owned(operation) || (length && !arguments) ||
        (storage && !tb_symbol_budget_reserve(storage, sizeof(TbSymbolOperation_t)))) {
        return NULL;
    }

    TbSymbolOperation_t *state = calloc(1, sizeof(*state));
    if (!state) {
        if (storage)
            (void)tb_symbol_budget_release(storage, sizeof(TbSymbolOperation_t));
        return NULL;
    }

    state->storage        = storage;
    state->decoder        = budgets.decoder;
    state->arguments      = arguments;
    state->length         = length;
    state->code           = operation;
    state->descriptors[0] = -1;
    state->descriptors[1] = -1;
    state->string_count   = operation == TB_SYMBOL_OPERATION_ACQUIRE ? 2 : 1;

    if (operation == TB_SYMBOL_OPERATION_DISCOVERY_USAGE) {
        state->discovery_owner = budgets.discovery;
        if (!budgets.discovery || !storage)
            state->outcome = TB_SYMBOL_UNSUPPORTED;
        return state;
    }

    if ((operation >= TB_SYMBOL_OPERATION_DISCOVERY_BUILD &&
         operation <= TB_SYMBOL_OPERATION_DISCOVERY_MERGED) ||
        operation == TB_SYMBOL_OPERATION_DISCOVERY_DETAILS ||
        operation == TB_SYMBOL_OPERATION_SOURCE_LOCATIONS ||
        (operation == TB_SYMBOL_OPERATION_RECORD_PREPARE ||
          operation == TB_SYMBOL_OPERATION_SCALAR_PREPARE)) {
        if (!budgets.discovery) {
            state->outcome = TB_SYMBOL_UNSUPPORTED;
        } else {
            state->discovery =
                tb_symbol_discovery_work_create(budgets.discovery, operation, arguments, length);
            if (!state->discovery)
                state->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        }
        return state;
    }

    switch (operation) {
    case TB_SYMBOL_OPERATION_ACQUIRE:
        state->word_count = 4;
        break;
    case TB_SYMBOL_OPERATION_REMOVE_FILE:
        state->word_count = 5;
        break;
    case TB_SYMBOL_OPERATION_COMPARE:
        state->word_count = 9;
        break;
    case TB_SYMBOL_OPERATION_REMOVE_STORAGE:
        state->word_count = 2;
        break;
    case TB_SYMBOL_OPERATION_BACKING_READ:
    case TB_SYMBOL_OPERATION_COMPANION_INSPECT:
    case TB_SYMBOL_OPERATION_NATIVE_IMAGE:
        state->word_count = 8;
        break;
    case TB_SYMBOL_OPERATION_CATALOG_PLAN:
        state->word_count = 6;
        break;
    case TB_SYMBOL_OPERATION_ELF_VALIDATE:
        state->word_count = 7;
        break;
    case TB_SYMBOL_OPERATION_DISCARD_EMPTY:
        state->word_count = 3;
        break;
    default:
        break;
    }

    return state;
}


static void fail(TbSymbolOperation_t *state, TbSymbolOutcome_e outcome)
{
    state->outcome = outcome;
    state->phase = OPERATION_DONE;
}


static void io_failure(TbSymbolOperation_t *state)
{
    state->system_error = errno;

    bool resource = errno == ENOMEM || errno == ENOSPC || errno == EDQUOT || errno == EMFILE ||
                    errno == ENFILE || errno == EFBIG;

    fail(state, resource ? TB_SYMBOL_RESOURCE_FAILURE : TB_SYMBOL_OPERATIONAL_FAILURE);
}


static void parse_header(TbSymbolOperation_t *state, size_t max_bytes)
{
    unsigned width = state->field < state->word_count ? 8 : 4;
    size_t count = width - state->field_bytes;
    if (count > max_bytes)
        count = max_bytes;

    if (count > state->length - state->cursor) {
        fail(state, TB_SYMBOL_MALFORMED);
        return;
    }

    for (size_t i = 0; i < count; ++i)
        state->accumulator = (state->accumulator << 8U) | state->arguments[state->cursor++];

    state->field_bytes += (unsigned)count;

    if (state->field_bytes != width)
        return;

    if (state->field < state->word_count)
        state->words[state->field] = state->accumulator;
    else
        state->string_lengths[state->field - state->word_count] = (uint32_t)state->accumulator;
    ++state->field;
    state->field_bytes = 0;
    state->accumulator = 0;

    if (state->field == state->word_count + state->string_count)
        state->phase = OPERATION_LAYOUT;
}


static void layout(TbSymbolOperation_t *state)
{
    size_t remaining = state->length - state->cursor;
    for (unsigned i = 0; i < state->string_count; ++i) {
        size_t length = state->string_lengths[i];
        if (length < 2 || length > remaining) {
            fail(state, TB_SYMBOL_MALFORMED);
            return;
        }

        state->strings[i] = (const char *)state->arguments + state->cursor;
        state->cursor += length;
        remaining -= length;
    }

    if (remaining) {
        fail(state, TB_SYMBOL_MALFORMED);
        return;
    }

    switch (state->code) {
    case TB_SYMBOL_OPERATION_ACQUIRE:
        state->bytes = state->words[0];
        state->slots[0] = state->words[1];
        state->namespace_key = (TbSymbolStorageKey_t) {
            .device = state->words[2],
            .inode  = state->words[3]
        };

        if (!state->bytes || !state->slots[0])
            fail(state, TB_SYMBOL_MALFORMED);
        break;
    case TB_SYMBOL_OPERATION_REMOVE_FILE:
    case TB_SYMBOL_OPERATION_DISCARD_EMPTY:
        state->slots[0] = state->words[0];
        state->namespace_key = (TbSymbolStorageKey_t) {
            .device = state->words[1],
            .inode  = state->words[2]
        };

        if (state->code == TB_SYMBOL_OPERATION_REMOVE_FILE) {
            state->files[0].key = (TbSymbolStorageKey_t) {
                .device = state->words[3],
                .inode  = state->words[4]
            };
        }

        if (!state->slots[0])
            fail(state, TB_SYMBOL_MALFORMED);
        break;
    case TB_SYMBOL_OPERATION_COMPARE:
        state->bytes = state->words[0];
        state->namespace_key = (TbSymbolStorageKey_t) {
            .device = state->words[1],
            .inode  = state->words[2]
        };

        for (unsigned i = 0; i < 2; ++i) {
            unsigned base = 3 + i * 3;

            state->slots[i] = state->words[base];
            state->files[i] = (TbSymbolStorageInfo_t) {
                .key = {
                    .device = state->words[base + 1],
                    .inode  = state->words[base + 2]
                },
                .bytes = state->bytes
            };
        }

        if (!state->slots[0] || !state->slots[1] || state->bytes > INT64_MAX)
            fail(state, TB_SYMBOL_MALFORMED);
        break;
    case TB_SYMBOL_OPERATION_BACKING_READ:
    case TB_SYMBOL_OPERATION_CATALOG_PLAN:
    case TB_SYMBOL_OPERATION_COMPANION_INSPECT:
    case TB_SYMBOL_OPERATION_ELF_VALIDATE:
    case TB_SYMBOL_OPERATION_NATIVE_IMAGE:
        state->bytes = state->words[0];
        state->slots[0] = state->words[1];
        state->namespace_key = (TbSymbolStorageKey_t) {
            .device = state->words[2],
            .inode  = state->words[3]
        };

        state->files[0] = (TbSymbolStorageInfo_t) {
            .key = {
                .device = state->words[4],
                .inode  = state->words[5]
            },
            .bytes = state->bytes
        };

        if (!state->slots[0] || state->bytes > INT64_MAX ||
            (state->code == TB_SYMBOL_OPERATION_NATIVE_IMAGE &&
             (state->words[6] <= 1 || state->words[6] > INT_MAX || !state->words[7])) ||
            (state->code == TB_SYMBOL_OPERATION_COMPANION_INSPECT &&
             (!state->words[6] || state->words[6] > TB_SYMBOL_COMPANION_PATH_BYTES ||
              !state->words[7] || state->words[7] > TB_SYMBOL_COMPANION_ID_BYTES))) {
            fail(state, TB_SYMBOL_MALFORMED);
        }
        break;
    case TB_SYMBOL_OPERATION_REMOVE_STORAGE:
        state->namespace_key = (TbSymbolStorageKey_t) {
            .device = state->words[0],
            .inode  = state->words[1]
        };

        break;
    default:
        break;
    }

    if (state->code == TB_SYMBOL_OPERATION_BACKING_READ &&
        (!state->words[7] || state->words[7] > TB_SYMBOL_FILE_WINDOW_BYTES ||
         !tb_symbol_range(state->words[6], state->words[7], state->bytes))) {
        fail(state, TB_SYMBOL_MALFORMED);
    }
    if (state->outcome == TB_SYMBOL_PENDING)
        state->phase = OPERATION_STRINGS;
}


static void validate_string(TbSymbolOperation_t *state, size_t max_bytes)
{
    unsigned index = state->string_index;
    size_t left = state->string_lengths[index] - state->string_offset;
    size_t count = left < max_bytes ? left : max_bytes;
    const char *start = state->strings[index] + state->string_offset;
    const char *zero = memchr(start, 0, count);
    if ((zero && (zero != start + count - 1 || count != left)) || (!zero && count == left)) {
        fail(state, TB_SYMBOL_MALFORMED);
        return;
    }

    state->string_offset += count;

    if (state->string_offset == state->string_lengths[index]) {
        state->string_offset = 0;

        if (++state->string_index == state->string_count)
            state->phase = OPERATION_NAMESPACE_INIT;
    }
}


static void namespace_step(TbSymbolOperation_t *state)
{
    TbSymbolOutcome_e result = tb_symbol_storage_step(state->namespace);
    if (result == TB_SYMBOL_PENDING)
        return;

    if (result != TB_SYMBOL_SUCCESS) {
        state->system_error = tb_symbol_storage_error(state->namespace);
        state->detail = TB_SYMBOL_DETAIL_NAMESPACE;

        TbSymbolStorageKey_t key;
        if (state->code == TB_SYMBOL_OPERATION_REMOVE_STORAGE && result == TB_SYMBOL_UNSUPPORTED &&
            tb_symbol_storage_key(state->namespace, &key)) {
            /* A rejected data-storage profile does not prevent removal of an
             * identified empty owned directory. All identity/protection checks
             * must already have passed, and rmdir still refuses any entries. */
            state->system_error = 0;
            state->detail = 0;
            state->phase = OPERATION_REMOVE_NAMESPACE;
        } else if (state->code == TB_SYMBOL_OPERATION_REMOVE_STORAGE && state->system_error == ENOENT) {
            state->system_error = 0;
            fail(state, TB_SYMBOL_SUCCESS);
        } else {
            fail(state, result);
        }

        return;
    }

    switch (state->code) {
    case TB_SYMBOL_OPERATION_CREATE_STORAGE: {
        TbSymbolStorageKey_t key;
        if (!tb_symbol_storage_key(state->namespace, &key)) {
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
            return;
        }

        tb_symbol_protocol_put(state->reply.result, key.device, 8);
        tb_symbol_protocol_put(state->reply.result + 8, key.inode, 8);
        state->result_length = 16;
        fail(state, TB_SYMBOL_SUCCESS);
        break;
    }
    case TB_SYMBOL_OPERATION_ACQUIRE:
        state->phase = OPERATION_ACQUIRE_INIT;
        break;
    case TB_SYMBOL_OPERATION_BACKING_READ:
    case TB_SYMBOL_OPERATION_CATALOG_PLAN:
    case TB_SYMBOL_OPERATION_COMPANION_INSPECT:
    case TB_SYMBOL_OPERATION_ELF_VALIDATE:
    case TB_SYMBOL_OPERATION_NATIVE_IMAGE:
        state->phase = OPERATION_ELF_OPEN;
        break;
    case TB_SYMBOL_OPERATION_COMPARE:
        state->phase = OPERATION_LEFT;
        break;
    case TB_SYMBOL_OPERATION_REMOVE_FILE:
        state->phase = OPERATION_REMOVE_FILE;
        break;
    case TB_SYMBOL_OPERATION_REMOVE_STORAGE:
        state->phase = OPERATION_REMOVE_NAMESPACE;
        break;
    default:
        state->phase = OPERATION_DISCARD_EMPTY;
        break;
    }
}


static void elf_complete(TbSymbolOperation_t *state)
{
    TbSymbolSectionsView_t directory;
    TbSymbolSymbolsView_t symbols = {0};
    if (!tb_symbol_sections_view(state->sections, &directory) ||
        (state->symbols && !tb_symbol_symbols_view(state->symbols, &symbols))) {
        fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
        return;
    }

    tb_symbol_protocol_put(state->reply.result, directory.count, 8);
    tb_symbol_protocol_put(state->reply.result + 8, state->words[6], 8);
    tb_symbol_protocol_put(state->reply.result + 16, symbols.count, 8);
    tb_symbol_protocol_put(state->reply.result + 24, directory.header->object_type, 4);
    tb_symbol_protocol_put(state->reply.result + 28, directory.header->machine, 4);
    tb_symbol_protocol_put(state->reply.result + 32, directory.header->address_bytes, 4);
    tb_symbol_protocol_put(state->reply.result + 36,
                           directory.header->byte_order == TB_SYMBOL_LITTLE_ENDIAN ? 1 : 2, 4);
    tb_symbol_protocol_put(state->reply.result + 40,
                           directory.names == TB_SYMBOL_SECTION_NAMES_AVAILABLE ? 1 :
                           directory.names == TB_SYMBOL_SECTION_NAMES_COMPRESSED ? 2 : 0, 4);
    tb_symbol_protocol_put(state->reply.result + 44,
                           state->symbols ? directory.entries[state->words[6]].header.type : 0, 4);
    tb_symbol_protocol_put(state->reply.result + 48, state->bytes, 8);
    state->result_length = sizeof(state->reply.result);
    fail(state, TB_SYMBOL_SUCCESS);
}


static void elf_sections(TbSymbolOperation_t *state, size_t max_bytes)
{
    TbSymbolOutcome_e outcome = tb_symbol_sections_step(state->sections, max_bytes);
    if (outcome == TB_SYMBOL_PENDING)
        return;

    if (outcome != TB_SYMBOL_SUCCESS) {
        TbSymbolSectionsFailure_t failure = tb_symbol_sections_failure(state->sections);

        state->detail = TB_SYMBOL_DETAIL_ELF_SECTIONS | (uint32_t)failure.reason;
        if (state->code == TB_SYMBOL_OPERATION_NATIVE_IMAGE && failure.read.reason == TB_SYMBOL_FILE_CHANGED)
            state->detail = TB_SYMBOL_DETAIL_NATIVE_BACKING_CHANGED;
        state->record_index = failure.section_index;
        state->system_error = failure.system_error ? failure.system_error : failure.read.system_error;
        fail(state, outcome);

        return;
    }

    if (state->code == TB_SYMBOL_OPERATION_CATALOG_PLAN) {
        TbSymbolSectionsView_t directory;
        if (!tb_symbol_sections_view(state->sections, &directory)) {
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
            return;
        }
        state->catalog_plan = tb_symbol_catalog_plan_create(directory, state->descriptors[0], state->decoder);
        if (!state->catalog_plan)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else
            state->phase = OPERATION_CATALOG_PLAN;
        return;
    }

    if (state->code == TB_SYMBOL_OPERATION_NATIVE_IMAGE) {
        TbSymbolSectionsView_t directory;
        if (!tb_symbol_sections_view(state->sections, &directory) || state->words[7] >= directory.count) {
            fail(state, TB_SYMBOL_MALFORMED);
            return;
        }
        state->native_image = tb_symbol_native_image_create((TbSymbolNativeImageRequest_t) {
            .directory  = directory,
            .section    = state->words[7],
            .descriptor = state->descriptors[0],
            .pid        = (pid_t)state->words[6]
        }, state->decoder);
        if (!state->native_image)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else
            state->phase = OPERATION_NATIVE_IMAGE;
        return;
    }

    if (state->words[6] == UINT64_MAX) {
        elf_complete(state);
        return;
    }

    TbSymbolSectionsView_t directory;
    if (!tb_symbol_sections_view(state->sections, &directory)) {
        fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
    } else if (state->words[6] >= directory.count) {
        state->detail = TB_SYMBOL_DETAIL_ELF_SELECTION;
        state->record_index = state->words[6];
        fail(state, TB_SYMBOL_MALFORMED);
    } else {
        state->symbols = tb_symbol_symbols_create(directory, (TbSymbolTableSelection_t) {
            .section_index = state->words[6],
            .descriptor    = state->descriptors[0]
        }, state->decoder);

        if (!state->symbols)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else
            state->phase = OPERATION_ELF_SYMBOLS;
    }
}


static void elf_symbols(TbSymbolOperation_t *state, size_t max_bytes)
{
    TbSymbolOutcome_e outcome = tb_symbol_symbols_step(state->symbols, max_bytes);
    if (outcome == TB_SYMBOL_SUCCESS) {
        elf_complete(state);
    } else if (outcome != TB_SYMBOL_PENDING) {
        TbSymbolSymbolsFailure_t failure = tb_symbol_symbols_failure(state->symbols);

        state->detail = TB_SYMBOL_DETAIL_ELF_SYMBOLS | (uint32_t)failure.reason;
        state->record_index = failure.record_index;
        state->system_error = failure.system_error ? failure.system_error : failure.read.system_error;
        fail(state, outcome);
    }
}


static void catalog_plan_step(TbSymbolOperation_t *state, size_t max_bytes)
{
    TbSymbolOutcome_e outcome = tb_symbol_catalog_plan_step(state->catalog_plan, max_bytes);
    if (outcome == TB_SYMBOL_SUCCESS) {
        TbSymbolCatalogRecipe_t recipe;
        if (!tb_symbol_catalog_plan_view(state->catalog_plan, &recipe)) {
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
            return;
        }

        size_t bytes = tb_symbol_catalog_recipe_bytes(&recipe);
        if (!bytes || !tb_symbol_budget_reserve(state->decoder, bytes)) {
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }
        state->metadata_result = malloc(bytes);
        if (!state->metadata_result) {
            (void)tb_symbol_budget_release(state->decoder, bytes);
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }

        state->metadata_bytes = bytes;
        if (!tb_symbol_catalog_recipe_encode(&recipe, state->metadata_result, bytes)) {
            fail(state, TB_SYMBOL_MALFORMED);
            return;
        }
        state->result_length = bytes;
        fail(state, TB_SYMBOL_SUCCESS);
    } else if (outcome != TB_SYMBOL_PENDING) {
        TbSymbolFileFailure_t failure = tb_symbol_catalog_plan_failure(state->catalog_plan);
        state->detail = TB_SYMBOL_DETAIL_ELF_SELECTION | (uint32_t)failure.reason;
        state->system_error = failure.system_error;
        fail(state, outcome);
    }
}


static void companion_step(TbSymbolOperation_t *state, size_t max_bytes)
{
    TbSymbolOutcome_e outcome = tb_symbol_companion_scan_step(state->companion, max_bytes);
    if (outcome == TB_SYMBOL_SUCCESS) {
        TbSymbolCompanionInventory_t view;
        if (!tb_symbol_companion_scan_view(state->companion, &view)) {
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
            return;
        }

        size_t bytes = tb_symbol_companion_receipt_size(&view);
        if (!bytes || !tb_symbol_budget_reserve(state->decoder, bytes)) {
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }

        state->metadata_result = malloc(bytes);
        if (!state->metadata_result) {
            (void)tb_symbol_budget_release(state->decoder, bytes);
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }

        state->metadata_bytes = bytes;
        if (!tb_symbol_companion_receipt_encode(&view, state->metadata_result, bytes)) {
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
            return;
        }

        state->result_length = bytes;
        fail(state, TB_SYMBOL_SUCCESS);
    } else if (outcome != TB_SYMBOL_PENDING) {
        TbSymbolCompanionScanFailure_t failure = tb_symbol_companion_scan_failure(state->companion);

        state->detail = failure.directory.reason ?
            TB_SYMBOL_DETAIL_COMPANION_SECTIONS | (uint32_t)failure.directory.reason :
            failure.read.reason ? TB_SYMBOL_DETAIL_COMPANION_READ | (uint32_t)failure.read.reason :
                                  TB_SYMBOL_DETAIL_COMPANION | (uint32_t)failure.metadata;
        state->record_index = failure.directory.reason ? failure.directory.section_index :
                                                        failure.section;
        state->system_error = failure.read.system_error ? failure.read.system_error :
                              failure.directory.read.system_error ? failure.directory.read.system_error :
                                                                    failure.directory.system_error;

        fail(state, outcome);
    }
}


static void acquire_step(TbSymbolOperation_t *state, size_t max_bytes)
{
    TbSymbolOutcome_e result = tb_symbol_acquire_step(state->acquisition, max_bytes);
    if (result == TB_SYMBOL_PENDING)
        return;

    if (result != TB_SYMBOL_SUCCESS) {
        state->detail = (uint32_t)tb_symbol_acquire_failure(state->acquisition, &state->system_error);
        fail(state, result);
        return;
    }

    TbSymbolAcquiredBytes_t bytes;
    if (!tb_symbol_acquire_take(state->acquisition, &bytes)) {
        fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
        return;
    }

    state->descriptors[0] = bytes.descriptor;
    tb_symbol_protocol_put(state->reply.result, bytes.bytes, 8);
    tb_symbol_protocol_put(state->reply.result + 8, bytes.key.device, 8);
    tb_symbol_protocol_put(state->reply.result + 16, bytes.key.inode, 8);
    memcpy(state->reply.result + 24, bytes.digest, sizeof(bytes.digest));
    state->result_length = sizeof(state->reply.result);
    fail(state, TB_SYMBOL_SUCCESS);
}


static void usage_step(TbSymbolOperation_t *state)
{
    if (state->length != 8 || !tb_symbol_protocol_get(state->arguments, 8)) {
        fail(state, TB_SYMBOL_MALFORMED);
        return;
    }

    TbSymbolDiscoveryUsage_t usage;
    if (!tb_symbol_discovery_usage(state->discovery_owner,
                                   tb_symbol_protocol_get(state->arguments, 8), &usage)) {
        fail(state, TB_SYMBOL_STALE);
        return;
    }

    const unsigned char magic[] = {0x54, 0x42, 0x44, 0x4d, 0, 0, 0, 1};
    memcpy(state->reply.usage, magic, sizeof(magic));
    uint64_t values[] = {
        usage.generation, usage.decoder_limit, usage.decoder_used, usage.decoder_peak,
        usage.entries, usage.lookup_entries, usage.lookup_index_bytes,
        state->storage->limit, state->storage->used, state->storage->peak
    };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
        tb_symbol_protocol_put(state->reply.usage + 8 + i * 8, values[i], 8);
    state->result_length = sizeof(state->reply.usage);
    state->progress = 1;
    fail(state, TB_SYMBOL_SUCCESS);
}


TbSymbolWorkResult_t tb_symbol_operation_step(TbSymbolOperation_t *state, size_t max_bytes)
{
    if (!state) {
        return (TbSymbolWorkResult_t) {
            .outcome = TB_SYMBOL_OPERATIONAL_FAILURE
        };
    }

    if (state->code == TB_SYMBOL_OPERATION_DISCOVERY_USAGE && state->outcome == TB_SYMBOL_PENDING) {
        if (max_bytes < 8 || max_bytes > TB_SYMBOL_WIRE_IO_BYTES)
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
        else
            usage_step(state);
    }

    if (state->discovery) {
        TbSymbolWorkResult_t result = tb_symbol_discovery_work_step(state->discovery, max_bytes);
        state->outcome = result.outcome;
        state->progress = result.progress;
        return result;
    }

    if (state->outcome != TB_SYMBOL_PENDING) {
        return (TbSymbolWorkResult_t) {
            .outcome  = state->outcome,
            .progress = state->progress
        };
    }

    if (!max_bytes || max_bytes > TB_SYMBOL_WIRE_IO_BYTES) {
        state->system_error = EINVAL;
        fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
    }

    OperationPhase_e before = state->phase;
    size_t cursor = state->cursor;
    size_t offset = state->string_offset;
    unsigned field = state->field;
    unsigned string_index = state->string_index;

    switch (state->phase) {
    case OPERATION_HEADER:
        parse_header(state, max_bytes);
        break;
    case OPERATION_LAYOUT:
        layout(state);
        break;
    case OPERATION_STRINGS:
        validate_string(state, max_bytes);
        break;
    case OPERATION_NAMESPACE_INIT: {
        if ((state->code == TB_SYMBOL_OPERATION_ELF_VALIDATE ||
             state->code == TB_SYMBOL_OPERATION_BACKING_READ ||
             state->code == TB_SYMBOL_OPERATION_CATALOG_PLAN ||
             state->code == TB_SYMBOL_OPERATION_NATIVE_IMAGE ||
             state->code == TB_SYMBOL_OPERATION_COMPANION_INSPECT) && !state->decoder) {
            state->detail = TB_SYMBOL_DETAIL_ELF_DISABLED;
            fail(state, TB_SYMBOL_UNSUPPORTED);
            break;
        }

        bool creating = state->code == TB_SYMBOL_OPERATION_CREATE_STORAGE;
        unsigned index = state->code == TB_SYMBOL_OPERATION_ACQUIRE ? 1 : 0;

        state->namespace = tb_symbol_storage_create(state->strings[index],
                                                    creating ? NULL : &state->namespace_key, state->storage);

        if (!state->namespace)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else
            state->phase = OPERATION_NAMESPACE;
        break;
    }
    case OPERATION_NAMESPACE:
        namespace_step(state);
        break;
    case OPERATION_ACQUIRE_INIT:
        state->acquisition = tb_symbol_acquire_create(state->strings[0], state->namespace,
                                                      state->slots[0], state->bytes, state->storage);

        if (!state->acquisition)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else {
            state->backend_progress = 0;
            state->phase = OPERATION_ACQUIRE;
        }
        break;
    case OPERATION_ACQUIRE:
        acquire_step(state, max_bytes);
        break;
    case OPERATION_LEFT:
    case OPERATION_RIGHT: {
        unsigned input = state->phase == OPERATION_LEFT ? 0 : 1;

        state->descriptors[input] = tb_symbol_storage_reader(state->namespace, state->slots[input],
                                                              &state->files[input]);

        if (state->descriptors[input] < 0) {
            state->detail = TB_SYMBOL_DETAIL_COMPARE | (UINT32_C(1) << input);
            io_failure(state);
        } else
            state->phase = input ? OPERATION_COMPARE_INIT : OPERATION_RIGHT;
        break;
    }
    case OPERATION_COMPARE_INIT:
        state->comparison = tb_symbol_equal_create(state->descriptors[0], state->descriptors[1],
                                                    state->bytes, state->storage);

        if (!state->comparison)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else {
            state->backend_progress = 0;
            state->phase = OPERATION_COMPARE;
        }
        break;
    case OPERATION_COMPARE: {
        TbSymbolOutcome_e result = tb_symbol_equal_step(state->comparison, max_bytes);
        if (result == TB_SYMBOL_SUCCESS) {
            bool equal;
            if (!tb_symbol_equal_result(state->comparison, &equal)) {
                fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
                break;
            }

            state->reply.result[0] = equal ? 1 : 0;
            state->result_length = 1;
            fail(state, TB_SYMBOL_SUCCESS);
        } else if (result != TB_SYMBOL_PENDING) {
            TbSymbolEqualityFailure_t failure = tb_symbol_equal_failure(state->comparison);

            state->detail = TB_SYMBOL_DETAIL_COMPARE | failure.input_mask;
            state->system_error = failure.system_error;
            fail(state, result);
        }
        break;
    }
    case OPERATION_ELF_OPEN:
        state->descriptors[0] = tb_symbol_storage_reader(state->namespace, state->slots[0], &state->files[0]);

        if (state->descriptors[0] < 0) {
            state->detail = TB_SYMBOL_DETAIL_ELF_OPEN;
            io_failure(state);
        } else {
            state->phase = OPERATION_ELF_INIT;
        }
        break;
    case OPERATION_ELF_INIT:
        if (state->code == TB_SYMBOL_OPERATION_BACKING_READ) {
            state->reader = tb_symbol_file_create(state->files[0], state->descriptors[0], state->decoder);
            size_t bytes = (size_t)state->words[7];
            if (!bytes || bytes > TB_SYMBOL_FILE_WINDOW_BYTES || !state->reader ||
                !tb_symbol_budget_reserve(state->decoder, bytes)) {
                fail(state, TB_SYMBOL_RESOURCE_FAILURE);
                break;
            }
            state->metadata_result = malloc(bytes);
            if (!state->metadata_result) {
                (void)tb_symbol_budget_release(state->decoder, bytes);
                fail(state, TB_SYMBOL_RESOURCE_FAILURE);
                break;
            }
            state->metadata_bytes = bytes;
            if (!tb_symbol_file_request(state->reader, (TbSymbolFileRange_t) {
                .offset = state->words[6],
                .bytes  = bytes
            })) {
                fail(state, TB_SYMBOL_MALFORMED);
            } else {
                state->phase = OPERATION_BACKING_READ;
            }
            break;
        }
        if (state->code == TB_SYMBOL_OPERATION_COMPANION_INSPECT) {
            state->companion = tb_symbol_companion_scan_create(state->files[0], state->descriptors[0],
                (size_t)state->words[6], (size_t)state->words[7], state->decoder);
            if (!state->companion)
                fail(state, TB_SYMBOL_RESOURCE_FAILURE);
            else
                state->phase = OPERATION_COMPANION;
            break;
        }
        state->sections = tb_symbol_sections_create(state->files[0], state->descriptors[0], state->decoder);

        if (!state->sections)
            fail(state, TB_SYMBOL_RESOURCE_FAILURE);
        else
            state->phase = OPERATION_ELF_SECTIONS;
        break;
    case OPERATION_ELF_SECTIONS:
        elf_sections(state, max_bytes);
        break;
    case OPERATION_ELF_SYMBOLS:
        elf_symbols(state, max_bytes);
        break;
    case OPERATION_REMOVE_FILE:
        if (!tb_symbol_storage_unlink(state->namespace, state->slots[0], &state->files[0].key))
            io_failure(state);
        else
            fail(state, TB_SYMBOL_SUCCESS);
        break;
    case OPERATION_REMOVE_NAMESPACE:
        if (!tb_symbol_storage_remove(state->namespace))
            io_failure(state);
        else
            fail(state, TB_SYMBOL_SUCCESS);
        break;
    case OPERATION_DISCARD_EMPTY:
        if (!tb_symbol_storage_discard_empty(state->namespace, state->slots[0]))
            io_failure(state);
        else
            fail(state, TB_SYMBOL_SUCCESS);
        break;
    case OPERATION_BACKING_READ: {
        TbSymbolOutcome_e outcome = tb_symbol_file_step(state->reader, max_bytes);
        if (outcome == TB_SYMBOL_SUCCESS) {
            state->phase = OPERATION_BACKING_COPY;
        } else if (outcome != TB_SYMBOL_PENDING) {
            TbSymbolFileFailure_t failure = tb_symbol_file_failure(state->reader);
            state->detail = TB_SYMBOL_DETAIL_ELF_SELECTION | (uint32_t)failure.reason;
            state->system_error = failure.system_error;
            fail(state, outcome);
        }
        break;
    }
    case OPERATION_BACKING_COPY: {
        TbSymbolFileView_t view;
        if (!tb_symbol_file_view(state->reader, &view) || view.bytes != state->metadata_bytes ||
            state->metadata_copied > view.bytes) {
            fail(state, TB_SYMBOL_MALFORMED);
            break;
        }
        size_t bytes = view.bytes - state->metadata_copied;
        if (bytes > max_bytes)
            bytes = max_bytes;
        memcpy(state->metadata_result + state->metadata_copied, view.data + state->metadata_copied, bytes);
        state->metadata_copied += bytes;
        if (state->metadata_copied == view.bytes) {
            state->result_length = view.bytes;
            fail(state, TB_SYMBOL_SUCCESS);
        }
        break;
    }
    case OPERATION_CATALOG_PLAN:
        catalog_plan_step(state, max_bytes);
        break;
    case OPERATION_COMPANION:
        companion_step(state, max_bytes);
        break;
    case OPERATION_NATIVE_IMAGE: {
        TbSymbolOutcome_e outcome = tb_symbol_native_image_step(state->native_image, max_bytes);
        if (outcome == TB_SYMBOL_SUCCESS) {
            size_t count = tb_symbol_native_image_count(state->native_image);
            if (!count || count > TB_SYMBOL_RUNTIME_SECTIONS ||
                count > (SIZE_MAX - TB_SYMBOL_NATIVE_INVENTORY_HEADER) / TB_SYMBOL_NATIVE_IMAGE_RECEIPT) {
                fail(state, TB_SYMBOL_MALFORMED);
                break;
            }
            size_t bytes = TB_SYMBOL_NATIVE_INVENTORY_HEADER + count * TB_SYMBOL_NATIVE_IMAGE_RECEIPT;
            if (!tb_symbol_budget_reserve(state->decoder, bytes)) {
                fail(state, TB_SYMBOL_RESOURCE_FAILURE);
                break;
            }
            state->metadata_result = calloc(1, bytes);
            if (!state->metadata_result) {
                (void)tb_symbol_budget_release(state->decoder, bytes);
                fail(state, TB_SYMBOL_RESOURCE_FAILURE);
                break;
            }
            state->metadata_bytes = bytes;
            const unsigned char magic[] = {0x54, 0x42, 0x4e, 0x52, 0, 0, 0, 1};
            memcpy(state->metadata_result, magic, sizeof(magic));
            tb_symbol_protocol_put(state->metadata_result + 8, count, 8);
            state->metadata_copied = 0;
            state->phase = OPERATION_NATIVE_SERIALIZE;
        } else if (outcome != TB_SYMBOL_PENDING) {
            state->system_error = tb_symbol_native_image_error(state->native_image);
            if (tb_symbol_native_image_backing_changed(state->native_image))
                state->detail = TB_SYMBOL_DETAIL_NATIVE_BACKING_CHANGED;
            fail(state, outcome);
        }
        break;
    }
    case OPERATION_NATIVE_SERIALIZE: {
        TbSymbolNativeImageView_t view;
        size_t count = tb_symbol_native_image_count(state->native_image);
        if (!count || state->metadata_copied >= count ||
            !tb_symbol_native_image_at(state->native_image, state->metadata_copied, &view) ||
            !tb_symbol_native_image_encode(view, state->metadata_result + TB_SYMBOL_NATIVE_INVENTORY_HEADER +
                state->metadata_copied * TB_SYMBOL_NATIVE_IMAGE_RECEIPT, TB_SYMBOL_NATIVE_IMAGE_RECEIPT)) {
            fail(state, TB_SYMBOL_MALFORMED);
            break;
        }
        ++state->metadata_copied;
        if (state->metadata_copied == count) {
            state->result_length = state->metadata_bytes;
            fail(state, TB_SYMBOL_SUCCESS);
        }
        break;
    }
    case OPERATION_DONE:
        break;
    }

    uint64_t backend = state->native_image ?
                       tb_symbol_native_image_progress(state->native_image) + state->metadata_copied :
                       state->reader ? tb_symbol_file_progress(state->reader) + state->metadata_copied :
                       state->catalog_plan ? tb_symbol_catalog_plan_progress(state->catalog_plan) :
                       state->companion ? tb_symbol_companion_scan_progress(state->companion) :
                       state->symbols ? tb_symbol_symbols_progress(state->symbols) :
                       state->sections ? tb_symbol_sections_progress(state->sections) :
                       state->acquisition ? tb_symbol_acquire_progress(state->acquisition) :
                       state->comparison ? tb_symbol_equal_progress(state->comparison) :
                       tb_symbol_storage_progress(state->namespace);
    if (before != state->phase || cursor != state->cursor || offset != state->string_offset ||
        field != state->field || string_index != state->string_index || backend != state->backend_progress) {
        if (state->progress == UINT64_MAX) {
            state->system_error = EOVERFLOW;
            fail(state, TB_SYMBOL_OPERATIONAL_FAILURE);
        } else {
            ++state->progress;
        }
    }
    state->backend_progress = backend;

    return (TbSymbolWorkResult_t) {
        .outcome  = state->outcome,
        .progress = state->progress
    };
}


bool tb_symbol_operation_offer(const TbSymbolOperation_t *state, TbSymbolAcquireOffer_t *offer)
{
    if (!state || !offer || !state->acquisition)
        return false;

    TbSymbolAcquireOffer_t candidate;
    if (!tb_symbol_acquire_offer(state->acquisition, &candidate.bytes) ||
        !tb_symbol_acquire_storage_key(state->acquisition, &candidate.key)) {
        return false;
    }

    *offer = candidate;

    return true;
}


bool tb_symbol_operation_grant(TbSymbolOperation_t *state, uint64_t bytes)
{
    return state && state->phase == OPERATION_ACQUIRE &&
           tb_symbol_acquire_grant(state->acquisition, bytes);
}


TbSymbolOperationResult_t tb_symbol_operation_result(const TbSymbolOperation_t *state)
{
    TbSymbolOperationResult_t result = {
        .descriptor = -1
    };

    if (!state)
        return result;

    result.system_error = state->system_error;
    result.detail       = state->detail;
    result.record_index = state->record_index;
    if (state->discovery && state->outcome != TB_SYMBOL_SUCCESS && state->outcome != TB_SYMBOL_PENDING) {
        TbSymbolDiscoveryFailure_t failure = tb_symbol_discovery_work_failure(state->discovery);
        result.detail = TB_SYMBOL_DETAIL_DISCOVERY | ((uint32_t)failure.read << 8U) |
                        (failure.stage << 4U) | (uint32_t)failure.catalog;
        result.system_error = failure.system_error;
        result.record_index = failure.record;
    }

    if (state->code == TB_SYMBOL_OPERATION_CREATE_STORAGE && state->namespace) {
        if (tb_symbol_storage_created(state->namespace))
            result.detail |= TB_SYMBOL_DETAIL_CREATED;

        if (tb_symbol_storage_key(state->namespace, &result.key))
            result.detail |= TB_SYMBOL_DETAIL_HAS_KEY;
    } else if (state->acquisition && tb_symbol_acquire_storage_key(state->acquisition, &result.key)) {
        result.detail |= TB_SYMBOL_DETAIL_HAS_KEY | TB_SYMBOL_DETAIL_CREATED;
    }

    if (state->outcome == TB_SYMBOL_SUCCESS) {
        if (state->discovery) {
            (void)tb_symbol_discovery_work_result(state->discovery, &result.payload, &result.length);
            return result;
        }
        result.payload = state->code == TB_SYMBOL_OPERATION_DISCOVERY_USAGE ? state->reply.usage :
            state->metadata_result ? state->metadata_result : state->reply.result;
        result.length = state->result_length;

        if (state->code == TB_SYMBOL_OPERATION_ACQUIRE)
            result.descriptor = state->descriptors[0];
    }

    return result;
}


void tb_symbol_operation_destroy(TbSymbolOperation_t *state)
{
    if (!state)
        return;

    while (!tb_symbol_discovery_work_discard(state->discovery)) {}
    tb_symbol_native_image_destroy(state->native_image);
    tb_symbol_file_destroy(state->reader);
    tb_symbol_catalog_plan_destroy(state->catalog_plan);
    tb_symbol_companion_scan_destroy(state->companion);
    free(state->metadata_result);
    if (state->metadata_bytes)
        (void)tb_symbol_budget_release(state->decoder, state->metadata_bytes);
    tb_symbol_symbols_destroy(state->symbols);
    tb_symbol_sections_destroy(state->sections);
    tb_symbol_equal_destroy(state->comparison);
    tb_symbol_acquire_destroy(state->acquisition);

    for (unsigned i = 0; i < 2; ++i) {
        if (state->descriptors[i] >= 0)
            (void)close(state->descriptors[i]);
    }

    tb_symbol_storage_destroy(state->namespace);

    TbSymbolBudget_t *storage = state->storage;

    free(state);

    if (storage)
        (void)tb_symbol_budget_release(storage, sizeof(TbSymbolOperation_t));
}


bool tb_symbol_operation_retire(TbSymbolOperation_t *state)
{
    if (!state)
        return true;
    if (state->discovery) {
        if (!tb_symbol_discovery_work_discard(state->discovery))
            return false;
        state->discovery = NULL;
    }

    tb_symbol_operation_destroy(state);

    return true;
}
