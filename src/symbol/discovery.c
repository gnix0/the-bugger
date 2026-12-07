#include "discovery_internal.h"
#include "symbol/record_details.h"
#include "symbol/record_prepare.h"
#include "symbol/source_locations_wire.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct discovery_entry {
    struct discovery_entry *next;
    TbSymbolDiscovery_t    *owner;
    TbSymbolBudget_t        index_account;
    TbSymbolIndex_t        *index;
    uint64_t                handle;
    size_t                  references;
    size_t                  indexed_bytes;
    bool                    available;
    unsigned char           receipt[TB_SYMBOL_DISCOVERY_RECEIPT_BYTES];
} DiscoveryEntry_t;

struct tb_symbol_discovery {
    TbSymbolBudget_t *account;
    DiscoveryEntry_t *first;
    size_t            limit;
    size_t            entries;
    size_t            works;
    size_t            lookup_entries;
    size_t            lookup_index_bytes;
    uint64_t          sequence;
    uint64_t          generation;
};

typedef enum {
    DISCOVERY_PARSE,
    DISCOVERY_SELECTIONS,
    DISCOVERY_ASSOCIATIONS,
    DISCOVERY_ROOT,
    DISCOVERY_STORAGE,
    DISCOVERY_OPEN,
    DISCOVERY_SECTIONS,
    DISCOVERY_SOURCES,
    DISCOVERY_ELF,
    DISCOVERY_DWARF,
    DISCOVERY_ADOPT,
    DISCOVERY_NAME,
    DISCOVERY_PATH,
    DISCOVERY_SEARCH,
    DISCOVERY_WINDOW,
    DISCOVERY_DETAILS,
    DISCOVERY_PREPARE,
    DISCOVERY_SOURCE_LOCATIONS,
    DISCOVERY_DONE
} DiscoveryPhase_e;

struct tb_symbol_discovery_work {
    TbSymbolDiscovery_t            *owner;
    const unsigned char            *arguments;
    size_t                          bytes;
    uint32_t                        operation;
    DiscoveryPhase_e                phase;
    TbSymbolOutcome_e               outcome;
    uint64_t                        progress;
    size_t                          cursor;
    size_t                          root_bytes;
    size_t                          arrays_bytes;
    DiscoveryEntry_t               *entry;
    bool                            adopted;
    TbSymbolBudget_t                temporary;
    TbSymbolDiscoveryBuild_t        build;
    TbSymbolDiscoveryWindow_t       query;
    TbSymbolDwarfSourceSelection_t *selections;
    TbSymbolDwarfInfoAssociation_t *associations;
    TbSymbolStorage_t              *storage;
    int                             descriptor;
    TbSymbolSections_t             *sections;
    TbSymbolDwarfSources_t         *sources;
    TbSymbolElfCatalog_t           *elf;
    TbSymbolDwarfCatalog_t         *dwarf;
    TbSymbolRecordDetails_t        *details;
    TbSymbolRecordPrepare_t        *prepare;
    TbSymbolSourceLocations_t      *source_locations;
    TbSymbolSourceLocationsEnvelope_t source_request;
    unsigned char                 *source_payload;
    size_t                         source_payload_bytes;
    TbSymbolRecordId_t              selected;
    TbSymbolPattern_t              *name;
    TbSymbolPattern_t              *path;
    TbSymbolSearch_t               *search;
    TbSymbolWindow_t               *window;
    TbSymbolMerged_t               *merged;
    DiscoveryEntry_t              **entries;
    const TbSymbolIndex_t         **indexes;
    size_t                          member_count;
    size_t                          member_cursor;
    size_t                          member_bytes;
    size_t                          handles_at;
    TbSymbolDiscoveryReceipt_t      receipt;
    TbSymbolDiscoveryFailure_t      failure;
};

static bool preparation_operation(uint32_t operation)
{
    return operation == TB_SYMBOL_OPERATION_RECORD_PREPARE || operation == TB_SYMBOL_OPERATION_SCALAR_PREPARE;
}


static bool detail_operation(uint32_t operation)
{
    return operation == TB_SYMBOL_OPERATION_DISCOVERY_DETAILS || preparation_operation(operation) ||
        operation == TB_SYMBOL_OPERATION_SOURCE_LOCATIONS;
}


static void *allocate(TbSymbolBudget_t *account, size_t bytes)
{
    if (!tb_symbol_budget_reserve(account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(account, bytes);

    return result;
}


TbSymbolDiscovery_t *tb_symbol_discovery_create(TbSymbolBudget_t *decoder, TbSymbolDiscoveryConfig_t config)
{
    if (!decoder || !config.entries || !config.process_generation)
        return NULL;

    TbSymbolDiscovery_t *owner = allocate(decoder, sizeof(*owner));
    if (!owner)
        return NULL;

    owner->account    = decoder;
    owner->limit      = config.entries;
    owner->generation = config.process_generation;

    return owner;
}


static void entry_release(DiscoveryEntry_t *entry, unsigned references)
{
    if (!entry || !references || entry->references < references)
        return;

    entry->references -= references;
    if (entry->references)
        return;

    TbSymbolDiscovery_t *owner = entry->owner;
    tb_symbol_index_destroy(entry->index);
    free(entry);
    --owner->entries;
    (void)tb_symbol_budget_release(owner->account, sizeof(*entry));
}


static bool entry_unlink(DiscoveryEntry_t *entry)
{
    if (!entry || !entry->available)
        return false;

    DiscoveryEntry_t **link = &entry->owner->first;
    while (*link && *link != entry)
        link = &(*link)->next;
    if (!*link)
        return false;

    *link = entry->next;
    entry->available = false;
    if (entry->indexed_bytes) {
        --entry->owner->lookup_entries;
        entry->owner->lookup_index_bytes -= entry->indexed_bytes;
        entry->indexed_bytes = 0;
    }

    return true;
}


static void entry_remove(DiscoveryEntry_t *entry)
{
    if (entry_unlink(entry))
        entry_release(entry, 1);
}


bool tb_symbol_discovery_discard(TbSymbolDiscovery_t *owner)
{
    if (!owner)
        return true;
    if (owner->works)
        return false;
    if (owner->first) {
        entry_remove(owner->first);
        return false;
    }
    if (owner->entries)
        return false;

    TbSymbolBudget_t *account = owner->account;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(*owner));

    return true;
}


bool tb_symbol_discovery_usage(const TbSymbolDiscovery_t *owner, uint64_t generation,
                               TbSymbolDiscoveryUsage_t *usage)
{
    if (!owner || !usage || generation != owner->generation)
        return false;

    *usage = (TbSymbolDiscoveryUsage_t) {
        .generation         = owner->generation,
        .decoder_limit      = owner->account->limit,
        .decoder_used       = owner->account->used,
        .decoder_peak       = owner->account->peak,
        .entries            = owner->entries,
        .lookup_entries     = owner->lookup_entries,
        .lookup_index_bytes = owner->lookup_index_bytes
    };

    return true;
}


TbSymbolDiscoveryWork_t *tb_symbol_discovery_work_create(TbSymbolDiscovery_t *owner,
    uint32_t operation, const void *arguments, size_t bytes)
{
    if (!owner || (bytes && !arguments) || owner->works == SIZE_MAX ||
        bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES ||
        (operation != TB_SYMBOL_OPERATION_DISCOVERY_BUILD &&
         operation != TB_SYMBOL_OPERATION_DISCOVERY_QUERY &&
         operation != TB_SYMBOL_OPERATION_DISCOVERY_DROP &&
         operation != TB_SYMBOL_OPERATION_DISCOVERY_MERGED &&
         !detail_operation(operation))) {
        return NULL;
    }

    TbSymbolDiscoveryWork_t *work = allocate(owner->account, sizeof(*work));
    if (!work)
        return NULL;

    work->owner          = owner;
    work->arguments      = arguments;
    work->bytes          = bytes;
    work->operation      = operation;
    work->descriptor     = -1;
    work->failure.record = UINT64_MAX;
    ++owner->works;
    if (operation == TB_SYMBOL_OPERATION_SOURCE_LOCATIONS) {
        if (!tb_symbol_source_request_decode((TbSymbolMatchText_t) {
                .data = arguments,
                .bytes = bytes
            }, &work->source_request)) {
            work->outcome = TB_SYMBOL_MALFORMED;
            return work;
        }
        work->selected = work->source_request.source.record;
        work->arguments = work->source_request.recipe.data;
        work->bytes = work->source_request.recipe.bytes;
    } else if (operation == TB_SYMBOL_OPERATION_DISCOVERY_DETAILS ||
        preparation_operation(operation)) {
        if (bytes < 40 + TB_SYMBOL_DISCOVERY_BUILD_BYTES) {
            work->outcome = TB_SYMBOL_MALFORMED;
            return work;
        }
        const unsigned char *data = arguments;
        uint64_t kind = tb_symbol_protocol_get(data + 8, 8);
        work->selected = (TbSymbolRecordId_t) {
            .content_id    = tb_symbol_protocol_get(data, 8),
            .kind          = kind <= TB_SYMBOL_RECORD_DYNSYM ? (TbSymbolRecordKind_e)kind
                                                              : TB_SYMBOL_RECORD_INVALID,
            .section_index = tb_symbol_protocol_get(data + 16, 8),
            .unit_offset   = tb_symbol_protocol_get(data + 24, 8),
            .record_offset = tb_symbol_protocol_get(data + 32, 8)
        };
        if (!tb_symbol_record_valid(&work->selected))
            work->outcome = TB_SYMBOL_MALFORMED;
        work->arguments = data + 40;
        work->bytes -= 40;
    }

    return work;
}


static void finish(TbSymbolDiscoveryWork_t *work, TbSymbolOutcome_e outcome)
{
    if (outcome != TB_SYMBOL_SUCCESS)
        work->failure.stage = (unsigned)work->phase;

    work->outcome = outcome;
    work->phase   = DISCOVERY_DONE;
}


static void remember_read(TbSymbolDiscoveryWork_t *work, TbSymbolFileFailure_t failure)
{
    if (failure.reason != TB_SYMBOL_FILE_NONE &&
        (work->failure.read == TB_SYMBOL_FILE_NONE || failure.reason == TB_SYMBOL_FILE_CHANGED)) {
        work->failure.read         = failure.reason;
        work->failure.system_error = failure.system_error;
    }
}


static DiscoveryEntry_t *find(TbSymbolDiscovery_t *owner, uint64_t handle)
{
    for (DiscoveryEntry_t *entry = owner->first; entry; entry = entry->next) {
        if (entry->handle == handle)
            return entry;
    }

    return NULL;
}


static void parse(TbSymbolDiscoveryWork_t *work)
{
    if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_DROP) {
        if (work->bytes != 24 || memcmp(work->arguments, "TBDD", 4) != 0) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }
        if (tb_symbol_protocol_get(work->arguments + 4, 4) != 1) {
            finish(work, TB_SYMBOL_UNSUPPORTED);
            return;
        }
        if (!tb_symbol_protocol_get(work->arguments + 8, 8) ||
            !tb_symbol_protocol_get(work->arguments + 16, 8)) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }

        if (tb_symbol_protocol_get(work->arguments + 8, 8) != work->owner->generation) {
            finish(work, TB_SYMBOL_STALE);
            return;
        }
        DiscoveryEntry_t *entry = find(work->owner, tb_symbol_protocol_get(work->arguments + 16, 8));
        if (!entry) {
            finish(work, TB_SYMBOL_STALE);
            return;
        }
        entry_remove(entry);
        finish(work, TB_SYMBOL_SUCCESS);
        return;
    }
    if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_MERGED) {
        if (work->bytes < 16) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }
        uint64_t     nested      = tb_symbol_protocol_get(work->arguments, 8);
        uint64_t     count       = tb_symbol_protocol_get(work->arguments + 8, 8);
        const size_t member_size = sizeof(DiscoveryEntry_t *) + sizeof(const TbSymbolIndex_t *);

        if (nested > work->bytes - 16 || count > (work->bytes - 16 - nested) / 8 ||
            count * 8 != work->bytes - 16 - nested || count > work->owner->limit ||
            count > SIZE_MAX / member_size) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }
        TbSymbolOutcome_e outcome = tb_symbol_discovery_window_decode(work->arguments + 16,
            (size_t)nested, &work->query);
        if (outcome != TB_SYMBOL_SUCCESS) {
            finish(work, outcome);
            return;
        }
        if (work->query.process_generation != work->owner->generation) {
            finish(work, TB_SYMBOL_STALE);
            return;
        }
        work->member_count = (size_t)count;
        work->handles_at = 16 + (size_t)nested;
        if (count) {
            work->member_bytes = (size_t)count * member_size;
            work->entries = (DiscoveryEntry_t **)allocate(work->owner->account, work->member_bytes);
            if (!work->entries) {
                work->member_bytes = 0;
                finish(work, TB_SYMBOL_RESOURCE_FAILURE);
                return;
            }
            work->indexes = (const TbSymbolIndex_t **)(work->entries + work->member_count);
        }
        work->phase = DISCOVERY_SELECTIONS;
        return;
    }
    if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_QUERY) {
        TbSymbolOutcome_e outcome =
            tb_symbol_discovery_window_decode(work->arguments, work->bytes, &work->query);
        if (outcome != TB_SYMBOL_SUCCESS) {
            finish(work, outcome);
            return;
        }

        if (work->query.process_generation != work->owner->generation) {
            finish(work, TB_SYMBOL_STALE);
            return;
        }
        work->entry = find(work->owner, work->query.handle);
        if (!work->entry || !tb_symbol_index_ready(work->entry->index)) {
            work->entry = NULL;
            finish(work, TB_SYMBOL_STALE);
            return;
        }
        if (work->entry->references == SIZE_MAX) {
            work->entry = NULL;
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }
        ++work->entry->references;
        work->name = tb_symbol_pattern_create(work->query.name, work->owner->account);
        if (!work->name)
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        else
            work->phase = DISCOVERY_NAME;
        return;
    }

    TbSymbolOutcome_e outcome = tb_symbol_discovery_build_header(work->arguments, work->bytes, &work->build);
    if (outcome != TB_SYMBOL_SUCCESS) {
        finish(work, outcome);
        return;
    }
    bool detail = detail_operation(work->operation);
    if (detail && (work->selected.content_id != work->build.capture.content ||
        (work->selected.kind == TB_SYMBOL_RECORD_DIE && work->build.provenance != TB_SYMBOL_SEARCH_DWARF) ||
        (work->selected.kind == TB_SYMBOL_RECORD_SYMTAB &&
         !(work->build.provenance & (unsigned)TB_SYMBOL_SEARCH_SYMTAB)) ||
        (work->selected.kind == TB_SYMBOL_RECORD_DYNSYM &&
         !(work->build.provenance & (unsigned)TB_SYMBOL_SEARCH_DYNSYM)))) {
        finish(work, TB_SYMBOL_MALFORMED);
        return;
    }
    if (!detail && work->build.handle <= work->owner->sequence) {
        finish(work, TB_SYMBOL_STALE);
        return;
    }
    if (!detail && work->owner->entries == work->owner->limit) {
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        return;
    }
    if (!tb_symbol_budget_init_child(&work->temporary, work->build.temporary_bytes, work->owner->account)) {
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        return;
    }

    if (!detail) {
        DiscoveryEntry_t *entry = allocate(work->owner->account, sizeof(*entry));
        if (!entry) {
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }
        entry->owner      = work->owner;
        entry->handle     = work->build.handle;
        entry->references = 2;
        entry->available  = true;
        entry->next       = work->owner->first;
        work->owner->first = entry;
        work->owner->sequence = entry->handle;
        ++work->owner->entries;
        work->entry = entry;
        if (!tb_symbol_budget_init_child(&entry->index_account, work->build.index_bytes,
                                        work->owner->account)) {
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }
    }

    size_t count = work->build.selection_count;
    size_t associations = work->build.association_count;
    if (count > SIZE_MAX / sizeof(*work->selections) ||
        associations > (SIZE_MAX - count * sizeof(*work->selections)) / sizeof(*work->associations)) {
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        return;
    }
    size_t bytes = count * sizeof(*work->selections) + associations * sizeof(*work->associations);
    if (bytes) {
        work->selections = allocate(&work->temporary, bytes);
        if (!work->selections) {
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }
        work->arrays_bytes = bytes;
        work->associations = (TbSymbolDwarfInfoAssociation_t *)(work->selections + count);
    }
    work->build.selections   = work->selections;
    work->build.associations = work->associations;
    work->root_bytes = (size_t)tb_symbol_protocol_get(work->arguments + 288, 4);
    work->phase = DISCOVERY_SELECTIONS;
}


static void selections(TbSymbolDiscoveryWork_t *work)
{
    if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_MERGED) {
        if (work->member_cursor == work->member_count) {
            work->name = tb_symbol_pattern_create(work->query.name, work->owner->account);
            if (!work->name)
                finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            else
                work->phase = DISCOVERY_NAME;
            return;
        }
        size_t i = work->member_cursor;
        uint64_t handle = tb_symbol_protocol_get(work->arguments + work->handles_at + i * 8, 8);
        DiscoveryEntry_t *entry = find(work->owner, handle);
        if (!entry || !tb_symbol_index_ready(entry->index)) {
            finish(work, TB_SYMBOL_STALE);
            return;
        }
        if (entry->references == SIZE_MAX) {
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            return;
        }
        ++entry->references;
        work->entries[i] = entry;
        work->indexes[i] = entry->index;
        ++work->member_cursor;
        return;
    }

    if (work->cursor == work->build.selection_count) {
        work->cursor = 0;
        work->phase  = DISCOVERY_ASSOCIATIONS;
        return;
    }

    const unsigned char *data = work->arguments + TB_SYMBOL_DISCOVERY_BUILD_BYTES + work->cursor * 24;
    uint64_t kind = tb_symbol_protocol_get(data + 16, 8);
    if (kind > TB_SYMBOL_DWARF_TYPES) {
        finish(work, TB_SYMBOL_MALFORMED);
        return;
    }
    work->selections[work->cursor++] = (TbSymbolDwarfSourceSelection_t) {
        .section_index  = tb_symbol_protocol_get(data, 8),
        .abbrev_section = tb_symbol_protocol_get(data + 8, 8),
        .kind           = (TbSymbolDwarfSection_e)kind
    };
}


static void associations(TbSymbolDiscoveryWork_t *work)
{
    if (work->cursor == work->build.association_count) {
        work->cursor = 0;
        work->phase  = DISCOVERY_ROOT;
        return;
    }

    const unsigned char *data = work->arguments + TB_SYMBOL_DISCOVERY_BUILD_BYTES +
                                work->build.selection_count * 24 + work->cursor * 16;
    uint64_t source = tb_symbol_protocol_get(data, 8);
    uint64_t info = tb_symbol_protocol_get(data + 8, 8);
    if (source >= work->build.selection_count || info >= work->build.selection_count ||
        work->selections[info].kind != TB_SYMBOL_DWARF_INFO) {
        finish(work, TB_SYMBOL_MALFORMED);
        return;
    }
    work->associations[work->cursor++] = (TbSymbolDwarfInfoAssociation_t) {
        .source_scope = (size_t)source,
        .info_scope   = (size_t)info
    };
}


static void root(TbSymbolDiscoveryWork_t *work, size_t max_bytes)
{
    size_t remaining = work->root_bytes - work->cursor;
    size_t bytes = remaining < max_bytes ? remaining : max_bytes;
    for (size_t i = 0; i < bytes; ++i) {
        size_t at = work->cursor++;
        if ((work->build.root[at] == '\0') != (at + 1 == work->root_bytes)) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }
    }
    if (work->cursor != work->root_bytes)
        return;

    work->storage = tb_symbol_storage_create(work->build.root, &work->build.root_key, &work->temporary);
    if (!work->storage)
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
    else
        work->phase = DISCOVERY_STORAGE;
}


static TbSymbolOutcome_e dwarf_outcome(TbSymbolDwarfCatalogStatus_e status)
{
    switch (status) {
    case TB_SYMBOL_DWARF_CATALOG_PENDING: return TB_SYMBOL_PENDING;
    case TB_SYMBOL_DWARF_CATALOG_READY: return TB_SYMBOL_SUCCESS;
    case TB_SYMBOL_DWARF_CATALOG_RESOURCE: return TB_SYMBOL_RESOURCE_FAILURE;
    case TB_SYMBOL_DWARF_CATALOG_OPERATIONAL: return TB_SYMBOL_OPERATIONAL_FAILURE;
    case TB_SYMBOL_DWARF_CATALOG_CANCELLED: return TB_SYMBOL_CANCELLED;
    case TB_SYMBOL_DWARF_CATALOG_DEPENDENCY: return TB_SYMBOL_UNSUPPORTED;
    case TB_SYMBOL_DWARF_CATALOG_CONFLICT:
    case TB_SYMBOL_DWARF_CATALOG_MALFORMED:
    case TB_SYMBOL_DWARF_CATALOG_INVALID: return TB_SYMBOL_MALFORMED;
    }

    return TB_SYMBOL_OPERATIONAL_FAILURE;
}


static void detail_init(TbSymbolDiscoveryWork_t *work, TbSymbolSectionsView_t directory)
{
    if (work->operation == TB_SYMBOL_OPERATION_SOURCE_LOCATIONS) {
        TbSymbolPreparedLocation_t source = work->source_request.source;
        if (source.record.section_index >= directory.count ||
            source.source_record.section_index >= directory.count ||
            source.record.record_offset >= directory.entries[source.record.section_index].header.bytes ||
            source.source_record.record_offset >=
                directory.entries[source.source_record.section_index].header.bytes) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }
        work->source_locations = tb_symbol_source_locations_create((TbSymbolSourceLocationsRequest_t) {
            .recipe     = work->build,
            .directory  = directory,
            .sources    = work->sources,
            .source     = work->source_request.source,
            .line       = work->source_request.line,
            .capacity   = work->source_request.capacity,
            .descriptor = work->descriptor
        }, &work->temporary);
        if (!work->source_locations)
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        else
            work->phase = DISCOVERY_SOURCE_LOCATIONS;
        return;
    }

    if (preparation_operation(work->operation)) {
        work->prepare = tb_symbol_record_prepare_create(work->build, directory, work->sources,
            work->selected, work->operation == TB_SYMBOL_OPERATION_SCALAR_PREPARE,
            work->descriptor, &work->temporary);
        if (!work->prepare)
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        else
            work->phase = DISCOVERY_PREPARE;
        return;
    }

    work->details = tb_symbol_record_details_create(work->build, directory, work->sources,
        work->selected, work->descriptor, &work->temporary);
    if (!work->details)
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
    else
        work->phase = DISCOVERY_DETAILS;
}


static void catalog_init(TbSymbolDiscoveryWork_t *work, TbSymbolSectionsView_t directory)
{
    TbSymbolDiscoveryBuild_t request = work->build;
    if (detail_operation(work->operation) &&
        work->selected.kind != TB_SYMBOL_RECORD_DIE) {
        detail_init(work, directory);
        return;
    }
    if (request.provenance != TB_SYMBOL_SEARCH_DWARF) {
        work->elf = tb_symbol_elf_catalog_create((TbSymbolElfCatalogRequest_t) {
            .capture     = request.capture,
            .directory   = directory,
            .origin      = request.origin,
            .origin_path = request.origin_path,
            .descriptor  = work->descriptor,
            .provenance  = request.provenance,
            .entry_limit = request.entry_limit
        }, (TbSymbolElfCatalogBudgets_t) {
            .construction = &work->temporary,
            .index        = &work->entry->index_account
        });
        if (!work->elf)
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        else
            work->phase = DISCOVERY_ELF;
        return;
    }

    work->sources = tb_symbol_dwarf_sources_create((TbSymbolDwarfSourcesRequest_t) {
        .capture    = request.capture,
        .directory  = directory,
        .selections = request.selections,
        .count      = request.selection_count,
        .descriptor = work->descriptor,
        .limits     = request.sources
    }, &work->temporary);
    if (!work->sources)
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
    else
        work->phase = DISCOVERY_SOURCES;
}


static void dwarf_init(TbSymbolDiscoveryWork_t *work)
{
    TbSymbolSectionsView_t directory;
    if (!tb_symbol_sections_view(work->sections, &directory)) {
        finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
        return;
    }

    if (detail_operation(work->operation)) {
        detail_init(work, directory);
        return;
    }
    TbSymbolDiscoveryBuild_t request = work->build;
    work->dwarf = tb_symbol_dwarf_catalog_create((TbSymbolDwarfCatalogRequest_t) {
        .provenance = {
            .metadata = {
                .sources             = work->sources,
                .directory           = directory,
                .string_section      = request.string_section,
                .line_string_section = request.line_string_section,
                .offset_section      = request.offset_section,
                .descriptor          = work->descriptor,
                .text_bytes          = request.text_bytes
            },
            .line_section    = request.line_section,
            .line_entries    = request.line_entries,
            .line_fields     = request.line_fields,
            .line_rows       = request.line_rows,
            .line_files      = request.line_files,
            .path_bytes      = request.path_bytes,
            .image_directory = {
                .data  = request.image_directory.data,
                .bytes = request.image_directory.bytes
            }
        },
        .associations       = request.associations,
        .association_count  = request.association_count,
        .limits             = request.semantics,
        .origin             = request.origin,
        .origin_path        = request.origin_path,
        .entry_limit        = request.entry_limit
    }, (TbSymbolDwarfCatalogBudgets_t) {
        .construction = &work->temporary,
        .index        = &work->entry->index_account
    });
    if (!work->dwarf)
        finish(work, TB_SYMBOL_RESOURCE_FAILURE);
    else
        work->phase = DISCOVERY_DWARF;
}


static bool retire_build(TbSymbolDiscoveryWork_t *work)
{
    if (work->source_payload) {
        free(work->source_payload);
        work->source_payload = NULL;
        (void)tb_symbol_budget_release(&work->temporary, work->source_payload_bytes);
        work->source_payload_bytes = 0;
        return false;
    }
    if (work->source_locations) {
        if (tb_symbol_source_locations_discard(work->source_locations))
            work->source_locations = NULL;
        return false;
    }

    if (work->prepare) {
        if (tb_symbol_record_prepare_discard(work->prepare))
            work->prepare = NULL;
        return false;
    }

    if (work->details) {
        if (tb_symbol_record_details_discard(work->details))
            work->details = NULL;
        return false;
    }
    if (work->dwarf) {
        if (tb_symbol_dwarf_catalog_discard(work->dwarf))
            work->dwarf = NULL;
        return false;
    }
    if (work->elf) {
        tb_symbol_elf_catalog_destroy(work->elf);
        work->elf = NULL;
        return false;
    }
    if (work->sources) {
        if (tb_symbol_dwarf_sources_discard(work->sources))
            work->sources = NULL;
        return false;
    }
    if (work->sections) {
        tb_symbol_sections_destroy(work->sections);
        work->sections = NULL;
        return false;
    }
    if (work->descriptor >= 0) {
        (void)close(work->descriptor);
        work->descriptor = -1;
        return false;
    }
    if (work->storage) {
        tb_symbol_storage_destroy(work->storage);
        work->storage = NULL;
        return false;
    }
    if (work->arrays_bytes) {
        free(work->selections);
        work->selections   = NULL;
        work->associations = NULL;
        (void)tb_symbol_budget_release(&work->temporary, work->arrays_bytes);
        work->arrays_bytes = 0;
        return false;
    }

    return true;
}


static void query_step(TbSymbolDiscoveryWork_t *work)
{
    if (work->operation != TB_SYMBOL_OPERATION_DISCOVERY_MERGED &&
        (!work->entry || !work->entry->index)) {
        finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
        return;
    }

    if (work->phase == DISCOVERY_NAME || work->phase == DISCOVERY_PATH) {
        TbSymbolPattern_t *pattern = work->phase == DISCOVERY_NAME ? work->name : work->path;
        uint64_t before = tb_symbol_pattern_progress(pattern);
        TbSymbolOutcome_e outcome = tb_symbol_pattern_step(pattern, 256);
        if (before != tb_symbol_pattern_progress(pattern))
            ++work->progress;
        if (outcome == TB_SYMBOL_PENDING)
            return;
        if (outcome != TB_SYMBOL_SUCCESS) {
            finish(work, outcome);
            return;
        }
        if (work->phase == DISCOVERY_NAME && work->query.filter_path) {
            work->path = tb_symbol_pattern_create(work->query.path, work->owner->account);
            if (!work->path)
                finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            else
                work->phase = DISCOVERY_PATH;
            return;
        }

        if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_MERGED) {
            work->merged = tb_symbol_merged_build((TbSymbolMergedRequest_t) {
                .indexes = work->indexes,
                .count   = work->member_count,
                .search = {
                    .name        = work->name,
                    .source_path = work->path,
                    .kinds       = work->query.kinds,
                    .roles       = work->query.roles,
                    .provenance  = work->query.provenance,
                    .origins     = work->query.origins
                },
                .query = work->query.query,
                .begin = work->query.begin
            }, work->owner->account);
            if (!work->merged)
                finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            else
                work->phase = DISCOVERY_WINDOW;
            return;
        }
        work->search = tb_symbol_search_create(work->entry->index, (TbSymbolSearchRequest_t) {
            .name        = work->name,
            .source_path = work->path,
            .kinds       = work->query.kinds,
            .roles       = work->query.roles,
            .provenance  = work->query.provenance,
            .origins     = work->query.origins
        }, work->owner->account);
        if (!work->search)
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        else
            work->phase = DISCOVERY_SEARCH;
        return;
    }
    if (work->phase == DISCOVERY_SEARCH) {
        uint64_t before = tb_symbol_search_progress(work->search);
        TbSymbolOutcome_e outcome = tb_symbol_search_step(work->search, 256);
        if (before != tb_symbol_search_progress(work->search))
            ++work->progress;
        if (outcome == TB_SYMBOL_PENDING)
            return;
        if (outcome != TB_SYMBOL_SUCCESS) {
            finish(work, outcome);
            return;
        }

        size_t total = tb_symbol_search_count(work->search);
        if (work->query.begin % TB_SYMBOL_WINDOW_ROWS ||
            (total ? work->query.begin >= total : work->query.begin != 0)) {
            finish(work, TB_SYMBOL_MALFORMED);
            return;
        }

        work->window = tb_symbol_window_build(work->search, work->query.query, work->query.begin,
                                             work->owner->account);
        if (!work->window)
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
        else
            work->phase = DISCOVERY_WINDOW;
        return;
    }

    if (work->merged) {
        uint64_t before = tb_symbol_merged_progress(work->merged);
        TbSymbolOutcome_e outcome = tb_symbol_merged_step(work->merged);
        if (before != tb_symbol_merged_progress(work->merged))
            ++work->progress;
        if (outcome != TB_SYMBOL_PENDING)
            finish(work, outcome);
        return;
    }

    uint64_t before = tb_symbol_window_progress(work->window);
    TbSymbolOutcome_e outcome = tb_symbol_window_step(work->window);
    if (before != tb_symbol_window_progress(work->window))
        ++work->progress;
    if (outcome != TB_SYMBOL_PENDING)
        finish(work, outcome);
}


TbSymbolWorkResult_t tb_symbol_discovery_work_step(TbSymbolDiscoveryWork_t *work, size_t max_bytes)
{
    if (!work || max_bytes < TB_SYMBOL_DISCOVERY_MIN_BYTES || max_bytes > TB_SYMBOL_WIRE_IO_BYTES)
        return (TbSymbolWorkResult_t) {
            .outcome = TB_SYMBOL_MALFORMED
        };
    if (work->outcome != TB_SYMBOL_PENDING)
        return (TbSymbolWorkResult_t) {
            .outcome  = work->outcome,
            .progress = work->progress
        };
    if (work->entry && !work->entry->available &&
        work->operation == TB_SYMBOL_OPERATION_DISCOVERY_BUILD) {
        finish(work, TB_SYMBOL_STALE);
        return (TbSymbolWorkResult_t) {
            .outcome  = work->outcome,
            .progress = work->progress
        };
    }

    if (work->phase != DISCOVERY_PARSE && !work->entry &&
        work->operation != TB_SYMBOL_OPERATION_DISCOVERY_MERGED &&
        !detail_operation(work->operation)) {
        finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
        return (TbSymbolWorkResult_t) {
            .outcome  = work->outcome,
            .progress = work->progress
        };
    }

    DiscoveryPhase_e before_phase = work->phase;
    bool advanced = true;
    switch (work->phase) {
    case DISCOVERY_PARSE: parse(work); break;
    case DISCOVERY_SELECTIONS: selections(work); break;
    case DISCOVERY_ASSOCIATIONS: associations(work); break;
    case DISCOVERY_ROOT: root(work, max_bytes); break;
    case DISCOVERY_STORAGE: {
        uint64_t before = tb_symbol_storage_progress(work->storage);
        TbSymbolOutcome_e outcome = tb_symbol_storage_step(work->storage);
        advanced = before != tb_symbol_storage_progress(work->storage);
        if (outcome == TB_SYMBOL_SUCCESS)
            work->phase = DISCOVERY_OPEN;
        else if (outcome != TB_SYMBOL_PENDING) {
            work->failure.system_error = tb_symbol_storage_error(work->storage);
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_OPEN:
        work->descriptor = tb_symbol_storage_reader(work->storage, work->build.capture.slot,
                                                   &work->build.capture.backing);
        if (work->descriptor < 0) {
            work->failure.system_error = errno;
            finish(work, errno == ENOMEM || errno == EMFILE || errno == ENFILE ?
                TB_SYMBOL_RESOURCE_FAILURE : TB_SYMBOL_OPERATIONAL_FAILURE);
        } else {
            work->sections = tb_symbol_sections_create(work->build.capture.backing, work->descriptor,
                                                       &work->temporary);
            if (!work->sections)
                finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            else
                work->phase = DISCOVERY_SECTIONS;
        }
        break;
    case DISCOVERY_SECTIONS: {
        uint64_t before = tb_symbol_sections_progress(work->sections);
        TbSymbolOutcome_e outcome = tb_symbol_sections_step(work->sections, max_bytes);
        advanced = before != tb_symbol_sections_progress(work->sections);
        if (outcome == TB_SYMBOL_SUCCESS) {
            TbSymbolSectionsView_t directory;
            if (!tb_symbol_sections_view(work->sections, &directory))
                finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
            else
                catalog_init(work, directory);
        } else if (outcome != TB_SYMBOL_PENDING) {
            TbSymbolSectionsFailure_t failure = tb_symbol_sections_failure(work->sections);
            remember_read(work, failure.read);
            if (!work->failure.system_error)
                work->failure.system_error = failure.system_error;
            work->failure.record = failure.section_index;
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_SOURCES: {
        uint64_t before = tb_symbol_dwarf_sources_progress(work->sources);
        TbSymbolOutcome_e outcome = tb_symbol_dwarf_sources_step(work->sources, max_bytes);
        advanced = before != tb_symbol_dwarf_sources_progress(work->sources);
        if (outcome == TB_SYMBOL_SUCCESS)
            dwarf_init(work);
        else if (outcome != TB_SYMBOL_PENDING) {
            TbSymbolDwarfSourceFailure_t failure = tb_symbol_dwarf_sources_failure(work->sources);
            remember_read(work, failure.headers.read);
            remember_read(work, failure.abbreviation.read);
            remember_read(work, failure.dies.read);
            if (!work->failure.system_error)
                work->failure.system_error = failure.headers.system_error;
            work->failure.record = failure.unit_offset;
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_ELF: {
        uint64_t before = tb_symbol_elf_catalog_progress(work->elf);
        TbSymbolOutcome_e outcome = tb_symbol_elf_catalog_step(work->elf, max_bytes);
        advanced = before != tb_symbol_elf_catalog_progress(work->elf);
        if (outcome == TB_SYMBOL_SUCCESS) {
            if (!tb_symbol_elf_catalog_coverage(work->elf, &work->receipt.elf))
                finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
            else {
                work->entry->index = tb_symbol_elf_catalog_take_index(work->elf);
                work->phase = DISCOVERY_ADOPT;
            }
        } else if (outcome != TB_SYMBOL_PENDING) {
            TbSymbolElfCatalogFailure_t failure = tb_symbol_elf_catalog_failure(work->elf);
            remember_read(work, failure.read);
            remember_read(work, failure.symbols.read);
            if (!work->failure.system_error)
                work->failure.system_error = failure.symbols.system_error;
            work->failure.record = failure.entry;
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_DWARF: {
        uint64_t before = tb_symbol_dwarf_catalog_progress(work->dwarf);
        TbSymbolDwarfCatalogStatus_e status = tb_symbol_dwarf_catalog_step(work->dwarf, max_bytes);
        TbSymbolOutcome_e outcome = dwarf_outcome(status);
        advanced = before != tb_symbol_dwarf_catalog_progress(work->dwarf);
        if (outcome == TB_SYMBOL_SUCCESS) {
            if (!tb_symbol_dwarf_catalog_coverage(work->dwarf, &work->receipt.dwarf))
                finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
            else {
                work->entry->index = tb_symbol_dwarf_catalog_take_index(work->dwarf);
                work->phase = DISCOVERY_ADOPT;
            }
        } else if (outcome != TB_SYMBOL_PENDING) {
            TbSymbolDwarfCatalogFailure_t failure = tb_symbol_dwarf_catalog_failure(work->dwarf);
            work->failure.catalog = status;
            remember_read(work, failure.names.read);
            remember_read(work, failure.source.read);
            remember_read(work, failure.source.line.read);
            work->failure.record = failure.record.section_index ? failure.record.record_offset : UINT64_MAX;
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_SOURCE_LOCATIONS: {
        uint64_t before = tb_symbol_source_locations_progress(work->source_locations);
        TbSymbolOutcome_e outcome = tb_symbol_source_locations_step(work->source_locations, max_bytes);
        advanced = before != tb_symbol_source_locations_progress(work->source_locations);
        if (outcome == TB_SYMBOL_PENDING)
            break;
        if (outcome != TB_SYMBOL_SUCCESS) {
            remember_read(work, tb_symbol_source_locations_failure(work->source_locations));
            finish(work, outcome);
            break;
        }
        TbSymbolSourceLocationsView_t view;
        if (!tb_symbol_source_locations_view(work->source_locations, &view)) {
            finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
            break;
        }
        size_t bytes = tb_symbol_source_result_size(view);
        if (!bytes) {
            finish(work, TB_SYMBOL_MALFORMED);
            break;
        }
        work->source_payload = allocate(&work->temporary, bytes);
        if (!work->source_payload) {
            finish(work, TB_SYMBOL_RESOURCE_FAILURE);
            break;
        }
        work->source_payload_bytes = bytes;
        finish(work, tb_symbol_source_result_encode(view, work->source_payload, bytes)
            ? TB_SYMBOL_SUCCESS : TB_SYMBOL_MALFORMED);
        break;
    }
    case DISCOVERY_PREPARE: {
        uint64_t before = tb_symbol_record_prepare_progress(work->prepare);
        TbSymbolOutcome_e outcome = tb_symbol_record_prepare_step(work->prepare, max_bytes);
        advanced = before != tb_symbol_record_prepare_progress(work->prepare);
        if (outcome != TB_SYMBOL_PENDING) {
            if (outcome != TB_SYMBOL_SUCCESS)
                remember_read(work, tb_symbol_record_prepare_failure(work->prepare));
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_DETAILS: {
        uint64_t before = tb_symbol_record_details_progress(work->details);
        TbSymbolOutcome_e outcome = tb_symbol_record_details_step(work->details, max_bytes);
        advanced = before != tb_symbol_record_details_progress(work->details);
        if (outcome != TB_SYMBOL_PENDING) {
            if (outcome != TB_SYMBOL_SUCCESS)
                remember_read(work, tb_symbol_record_details_failure(work->details));
            finish(work, outcome);
        }
        break;
    }
    case DISCOVERY_ADOPT:
        if (retire_build(work)) {
            if (!work->entry || !tb_symbol_index_ready(work->entry->index)) {
                finish(work, TB_SYMBOL_OPERATIONAL_FAILURE);
                break;
            }
            work->receipt.handle             = work->build.handle;
            work->receipt.process_generation = work->owner->generation;
            work->receipt.capture            = work->build.capture;
            work->receipt.origin             = work->build.origin;
            work->receipt.provenance         = work->build.provenance;
            work->receipt.records            = tb_symbol_index_count(work->entry->index);
            (void)tb_symbol_discovery_receipt_encode(&work->receipt, work->entry->receipt);
            size_t index_bytes = work->entry->index_account.used;
            if (!index_bytes || index_bytes > SIZE_MAX - work->owner->lookup_index_bytes ||
                work->owner->lookup_entries == SIZE_MAX) {
                finish(work, TB_SYMBOL_RESOURCE_FAILURE);
                break;
            }
            work->entry->indexed_bytes = index_bytes;
            work->owner->lookup_index_bytes += index_bytes;
            ++work->owner->lookup_entries;
            work->adopted = true;
            finish(work, TB_SYMBOL_SUCCESS);
        }
        break;
    case DISCOVERY_NAME:
    case DISCOVERY_PATH:
    case DISCOVERY_SEARCH:
    case DISCOVERY_WINDOW:
        query_step(work);
        advanced = false;
        break;
    case DISCOVERY_DONE: break;
    }
    if (advanced || work->phase != before_phase)
        ++work->progress;

    return (TbSymbolWorkResult_t) {
        .outcome  = work->outcome,
        .progress = work->progress
    };
}


bool tb_symbol_discovery_work_result(const TbSymbolDiscoveryWork_t *work,
    const unsigned char **payload, size_t *bytes)
{
    if (!work || !payload || !bytes || work->outcome != TB_SYMBOL_SUCCESS)
        return false;
    if (work->operation == TB_SYMBOL_OPERATION_SOURCE_LOCATIONS) {
        *payload = work->source_payload;
        *bytes = work->source_payload_bytes;
    } else if (preparation_operation(work->operation)) {
        TbSymbolMatchText_t view;
        if (!tb_symbol_record_prepare_payload(work->prepare, &view))
            return false;
        *payload = view.data;
        *bytes = view.bytes;
    } else if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_DETAILS) {
        TbSymbolMatchText_t view;
        if (!tb_symbol_record_details_payload(work->details, &view))
            return false;
        *payload = view.data;
        *bytes = view.bytes;
    } else if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_BUILD) {
        *payload = work->entry->receipt;
        *bytes   = sizeof(work->entry->receipt);
    } else if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_QUERY || work->merged) {
        TbSymbolMatchText_t view;
        if (work->merged ? !tb_symbol_merged_payload(work->merged, &view) :
            !tb_symbol_window_payload(work->window, &view))
            return false;
        *payload = view.data;
        *bytes   = view.bytes;
    } else {
        *payload = NULL;
        *bytes   = 0;
    }

    return true;
}


bool tb_symbol_discovery_work_discard(TbSymbolDiscoveryWork_t *work)
{
    if (!work)
        return true;

    work->outcome = TB_SYMBOL_CANCELLED;
    if (!retire_build(work))
        return false;
    if (work->merged) {
        if (tb_symbol_merged_discard(work->merged))
            work->merged = NULL;
        return false;
    }
    if (work->entries) {
        if (work->member_cursor) {
            entry_release(work->entries[--work->member_cursor], 1);
            return false;
        }
        free((void *)work->entries);
        work->entries = NULL;
        work->indexes = NULL;
        (void)tb_symbol_budget_release(work->owner->account, work->member_bytes);
        return false;
    }
    if (work->window) {
        tb_symbol_window_destroy(work->window);
        work->window = NULL;
        return false;
    }
    if (work->search) {
        tb_symbol_search_destroy(work->search);
        work->search = NULL;
        return false;
    }
    if (work->path) {
        tb_symbol_pattern_destroy(work->path);
        work->path = NULL;
        return false;
    }
    if (work->name) {
        tb_symbol_pattern_destroy(work->name);
        work->name = NULL;
        return false;
    }
    if (work->entry) {
        unsigned references = 1;
        if (work->operation == TB_SYMBOL_OPERATION_DISCOVERY_BUILD && !work->adopted &&
            entry_unlink(work->entry)) {
            ++references;
        }
        entry_release(work->entry, references);
        work->entry = NULL;
        return false;
    }

    TbSymbolDiscovery_t *owner = work->owner;
    free(work);
    --owner->works;
    (void)tb_symbol_budget_release(owner->account, sizeof(*work));

    return true;
}


TbSymbolDiscoveryFailure_t tb_symbol_discovery_work_failure(const TbSymbolDiscoveryWork_t *work)
{
    return work ? work->failure : (TbSymbolDiscoveryFailure_t) {0};
}
