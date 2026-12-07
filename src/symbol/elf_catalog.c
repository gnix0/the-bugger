#include "symbol/elf_catalog.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    CATALOG_PREFLIGHT,
    CATALOG_ALLOCATE_RECORDS,
    CATALOG_SELECT,
    CATALOG_DECODE,
    CATALOG_COLLECT,
    CATALOG_ALLOCATE_NAMES,
    CATALOG_REQUEST_NAME,
    CATALOG_READ_NAME,
    CATALOG_COPY_NAME,
    CATALOG_BUILD_INDEX,
    CATALOG_INDEX
} CatalogPhase_e;

struct tb_symbol_elf_catalog {
    TbSymbolElfCatalogRequest_t  request;
    TbSymbolBudget_t            *construction;
    TbSymbolBudget_t            *index_account;
    TbSymbolSymbols_t           *symbols;
    TbSymbolFile_t              *file;
    TbSymbolIndex_t             *index;
    TbSymbolIndexRecord_t       *records;
    uint64_t                    *offsets;
    unsigned char               *names;
    TbSymbolSymbolsView_t        inventory;
    TbSymbolElfCatalogCoverage_t coverage;
    TbSymbolElfCatalogFailure_t  failure;
    uint64_t                     section;
    uint64_t                     entry;
    uint64_t                     progress;
    size_t                       capacity;
    size_t                       count;
    size_t                       array_allocation;
    size_t                       name_allocation;
    size_t                       name_bytes;
    size_t                       name_used;
    size_t                       cursor;
    size_t                       copied;
    size_t                       chunk_copied;
    CatalogPhase_e               phase;
    TbSymbolOutcome_e            outcome;
};

static bool selected(const TbSymbolElfCatalog_t *catalog, uint64_t section)
{
    uint32_t type = catalog->request.directory.entries[section].header.type;

    return (type == SHT_SYMTAB && (catalog->request.provenance & (unsigned)TB_SYMBOL_SEARCH_SYMTAB)) ||
           (type == SHT_DYNSYM && (catalog->request.provenance & (unsigned)TB_SYMBOL_SEARCH_DYNSYM));
}


static TbSymbolOutcome_e table_profile(const TbSymbolElfCatalog_t *catalog)
{
    const TbSymbolElfSection_t *table = &catalog->request.directory.entries[catalog->section].header;
    unsigned stride = catalog->request.directory.header->address_bytes == 4 ? 16 : 24;
    if ((table->flags & SHF_COMPRESSED) || table->entry_bytes > stride)
        return TB_SYMBOL_UNSUPPORTED;
    if (table->entry_bytes != stride || !table->bytes || table->bytes % stride)
        return TB_SYMBOL_MALFORMED;

    return TB_SYMBOL_SUCCESS;
}


static void fail(TbSymbolElfCatalog_t *catalog, TbSymbolOutcome_e outcome, TbSymbolElfCatalogFailure_e reason)
{
    catalog->outcome         = outcome;
    catalog->failure.reason  = reason;
    catalog->failure.section = catalog->section < catalog->request.directory.count ?
        catalog->section : UINT64_MAX;
    catalog->failure.entry = UINT64_MAX;
    if (reason == TB_SYMBOL_ELF_CATALOG_SYMBOLS) {
        catalog->failure.entry = catalog->failure.symbols.record_index;
    } else if (reason == TB_SYMBOL_ELF_CATALOG_NAME && catalog->cursor < catalog->count) {
        const TbSymbolRecordId_t *record = &catalog->records[catalog->cursor].identity;
        unsigned stride = catalog->request.directory.header->address_bytes == 4 ? 16 : 24;
        catalog->failure.section = record->section_index;
        catalog->failure.entry   = record->record_offset / stride;
    } else if (catalog->phase == CATALOG_COLLECT) {
        catalog->failure.entry = catalog->entry;
    }
}


TbSymbolElfCatalog_t *tb_symbol_elf_catalog_create(TbSymbolElfCatalogRequest_t request,
    TbSymbolElfCatalogBudgets_t budgets)
{
    const TbSymbolSectionsView_t *directory = &request.directory;
    if (!budgets.construction || !budgets.index || request.descriptor < 0 || !request.entry_limit ||
        !request.provenance || (request.provenance & ~6U) || !directory->header || !directory->layout ||
        !directory->entries || directory->count != directory->layout->sections.count ||
        (directory->header->address_bytes != 4 && directory->header->address_bytes != 8) ||
        (directory->header->object_type != ET_EXEC && directory->header->object_type != ET_DYN) ||
        directory->backing.bytes > INT64_MAX ||
        directory->backing.bytes != directory->header->file_bytes ||
        directory->backing.bytes != request.capture.backing.bytes ||
        directory->backing.key.device != request.capture.backing.key.device ||
        directory->backing.key.inode != request.capture.backing.key.inode ||
        !request.capture.context || !request.capture.revision || !request.capture.content ||
        !request.capture.content_revision || !request.capture.slot ||
        (request.origin_path.bytes && !request.origin_path.data) ||
        (request.origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY &&
         request.origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION)) {
        return NULL;
    }
    if (!tb_symbol_budget_reserve(budgets.construction, sizeof(TbSymbolElfCatalog_t)))
        return NULL;

    TbSymbolElfCatalog_t *catalog = calloc(1, sizeof(*catalog));
    if (!catalog) {
        (void)tb_symbol_budget_release(budgets.construction, sizeof(TbSymbolElfCatalog_t));
        return NULL;
    }

    catalog->request       = request;
    catalog->construction  = budgets.construction;
    catalog->index_account = budgets.index;

    return catalog;
}


static void preflight(TbSymbolElfCatalog_t *catalog)
{
    if (catalog->section == catalog->request.directory.count) {
        catalog->section = 0;
        catalog->phase = CATALOG_ALLOCATE_RECORDS;
        return;
    }
    if (selected(catalog, catalog->section)) {
        ++catalog->coverage.selected_tables;
        TbSymbolOutcome_e profile = table_profile(catalog);
        if (profile == TB_SYMBOL_UNSUPPORTED) {
            ++catalog->coverage.unsupported_tables;
        } else if (profile != TB_SYMBOL_SUCCESS) {
            fail(catalog, profile, TB_SYMBOL_ELF_CATALOG_TABLE);
            return;
        } else {
            const TbSymbolElfSection_t *table = &catalog->request.directory.entries[catalog->section].header;
            uint64_t count = table->bytes / table->entry_bytes;
            if (count > catalog->request.entry_limit - catalog->capacity ||
                count > SIZE_MAX / (sizeof(*catalog->records) + sizeof(*catalog->offsets)) -
                        catalog->capacity) {
                fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
                return;
            }
            catalog->capacity += (size_t)count;
        }
    }
    ++catalog->section;
}


static void allocate_records(TbSymbolElfCatalog_t *catalog)
{
    size_t bytes = catalog->capacity * (sizeof(*catalog->records) + sizeof(*catalog->offsets));
    if (!tb_symbol_budget_reserve(catalog->construction, bytes)) {
        fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
        return;
    }
    catalog->array_allocation = bytes;
    if (catalog->capacity) {
        catalog->records = malloc(catalog->capacity * sizeof(*catalog->records));
        catalog->offsets = malloc(catalog->capacity * sizeof(*catalog->offsets));
        if (!catalog->records || !catalog->offsets) {
            fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
            return;
        }
    }
    catalog->phase = CATALOG_SELECT;
}


static void select_table(TbSymbolElfCatalog_t *catalog)
{
    if (catalog->section == catalog->request.directory.count) {
        catalog->phase = CATALOG_ALLOCATE_NAMES;
        return;
    }
    if (!selected(catalog, catalog->section) || table_profile(catalog) == TB_SYMBOL_UNSUPPORTED) {
        ++catalog->section;
        return;
    }

    catalog->symbols = tb_symbol_symbols_create(catalog->request.directory, (TbSymbolTableSelection_t) {
        .section_index = catalog->section,
        .descriptor    = catalog->request.descriptor
    }, catalog->construction);
    if (!catalog->symbols) {
        fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
        return;
    }
    catalog->entry = 0;
    catalog->phase = CATALOG_DECODE;
}


static bool decode(TbSymbolElfCatalog_t *catalog, size_t max_bytes)
{
    uint64_t                 before  = tb_symbol_symbols_progress(catalog->symbols);
    TbSymbolOutcome_e        outcome = tb_symbol_symbols_step(catalog->symbols, max_bytes);
    TbSymbolSymbolsFailure_t failure = tb_symbol_symbols_failure(catalog->symbols);
    if (outcome == TB_SYMBOL_SUCCESS) {
        (void)tb_symbol_symbols_view(catalog->symbols, &catalog->inventory);
        ++catalog->coverage.validated_tables;
        catalog->coverage.raw_entries += catalog->inventory.count;
        catalog->phase = CATALOG_COLLECT;
    } else if (outcome == TB_SYMBOL_UNSUPPORTED &&
               (failure.reason == TB_SYMBOL_SYMBOLS_TABLE || failure.reason == TB_SYMBOL_SYMBOLS_STRINGS ||
                failure.reason == TB_SYMBOL_SYMBOLS_INDEX_TABLE)) {
        ++catalog->coverage.unsupported_tables;
        tb_symbol_symbols_destroy(catalog->symbols);
        catalog->symbols = NULL;
        ++catalog->section;
        catalog->phase = CATALOG_SELECT;
    } else if (outcome != TB_SYMBOL_PENDING) {
        catalog->failure.symbols = failure;
        fail(catalog, outcome, TB_SYMBOL_ELF_CATALOG_SYMBOLS);
    }

    return outcome != TB_SYMBOL_PENDING || before != tb_symbol_symbols_progress(catalog->symbols);
}


static void collect(TbSymbolElfCatalog_t *catalog)
{
    if (catalog->entry == catalog->inventory.count) {
        tb_symbol_symbols_destroy(catalog->symbols);
        catalog->symbols = NULL;
        ++catalog->section;
        catalog->phase = CATALOG_SELECT;
        return;
    }

    const TbSymbolElfEntry_t *source = &catalog->inventory.entries[catalog->entry];
    unsigned type = source->raw.info & 15U;
    if (source->reference == TB_SYMBOL_ELF_REF_UNDEFINED) {
        ++catalog->coverage.undefined_entries;
    } else if (source->reference != TB_SYMBOL_ELF_REF_ORDINARY) {
        ++catalog->coverage.special_entries;
    } else if (type == STT_NOTYPE) {
        ++catalog->coverage.untyped_entries;
    } else if (type == STT_SECTION || type == STT_FILE) {
        ++catalog->coverage.other_entries;
    } else if (type != STT_FUNC && type != STT_OBJECT && type != STT_TLS) {
        ++catalog->coverage.unsupported_entries;
    } else {
        if (catalog->count == catalog->capacity || source->name_bytes > SIZE_MAX - catalog->name_bytes) {
            fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
            return;
        }

        TbSymbolIndexRecord_t *record = &catalog->records[catalog->count];
        *record = (TbSymbolIndexRecord_t) {
            .identity = {
                .content_id    = catalog->request.capture.content,
                .kind          = catalog->inventory.kind,
                .section_index = catalog->inventory.table_section,
                .record_offset = source->record_offset
            },
            .kind = type == STT_FUNC ? TB_SYMBOL_ENTITY_FUNCTION : TB_SYMBOL_ENTITY_DATA,
            .role = TB_SYMBOL_ROLE_DEFINITION,
            .fields = {
                [TB_SYMBOL_INDEX_LINKAGE] = {
                    .text = {
                        .bytes = (size_t)source->name_bytes
                    },
                    .available = source->has_name
                }
            }
        };
        catalog->offsets[catalog->count++] = source->name_offset;
        catalog->name_bytes += (size_t)source->name_bytes;
        ++catalog->coverage.definitions;
        if (type == STT_TLS)
            ++catalog->coverage.tls_definitions;
    }
    ++catalog->entry;
}


static void allocate_names(TbSymbolElfCatalog_t *catalog)
{
    if (!catalog->name_bytes) {
        catalog->phase = CATALOG_BUILD_INDEX;
        return;
    }
    if (!tb_symbol_budget_reserve(catalog->construction, catalog->name_bytes)) {
        fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
        return;
    }

    catalog->name_allocation = catalog->name_bytes;
    catalog->names = malloc(catalog->name_bytes);
    catalog->file = tb_symbol_file_create(catalog->request.capture.backing, catalog->request.descriptor,
                                         catalog->construction);
    if (!catalog->names || !catalog->file) {
        fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
        return;
    }
    catalog->phase = CATALOG_REQUEST_NAME;
}


static void request_name(TbSymbolElfCatalog_t *catalog, size_t max_bytes)
{
    if (catalog->cursor == catalog->count) {
        catalog->phase = CATALOG_BUILD_INDEX;
        return;
    }

    TbSymbolIndexText_t *name = &catalog->records[catalog->cursor].fields[TB_SYMBOL_INDEX_LINKAGE];
    if (!name->text.bytes) {
        ++catalog->cursor;
        return;
    }

    name->text.data = catalog->names + catalog->name_used;
    size_t remaining = name->text.bytes - catalog->copied;
    if (!tb_symbol_file_request(catalog->file, (TbSymbolFileRange_t) {
        .offset = catalog->offsets[catalog->cursor] + catalog->copied,
        .bytes  = remaining < max_bytes ? remaining : max_bytes
    })) {
        fail(catalog, TB_SYMBOL_MALFORMED, TB_SYMBOL_ELF_CATALOG_NAME);
        return;
    }
    catalog->chunk_copied = 0;
    catalog->phase = CATALOG_READ_NAME;
}


static bool read_name(TbSymbolElfCatalog_t *catalog, size_t max_bytes)
{
    uint64_t before = tb_symbol_file_progress(catalog->file);
    TbSymbolOutcome_e outcome = tb_symbol_file_step(catalog->file, max_bytes);
    if (outcome == TB_SYMBOL_SUCCESS) {
        catalog->phase = CATALOG_COPY_NAME;
    } else if (outcome != TB_SYMBOL_PENDING) {
        catalog->failure.read = tb_symbol_file_failure(catalog->file);
        fail(catalog, outcome, TB_SYMBOL_ELF_CATALOG_NAME);
    }

    return outcome != TB_SYMBOL_PENDING || before != tb_symbol_file_progress(catalog->file);
}


static void copy_name(TbSymbolElfCatalog_t *catalog, size_t max_bytes)
{
    TbSymbolFileView_t view;
    if (!tb_symbol_file_view(catalog->file, &view)) {
        fail(catalog, TB_SYMBOL_OPERATIONAL_FAILURE, TB_SYMBOL_ELF_CATALOG_NAME);
        return;
    }

    size_t remaining = view.bytes - catalog->chunk_copied;
    size_t count = remaining < max_bytes ? remaining : max_bytes;
    memcpy(catalog->names + catalog->name_used + catalog->copied, view.data + catalog->chunk_copied, count);
    catalog->copied       += count;
    catalog->chunk_copied += count;
    if (catalog->chunk_copied == view.bytes) {
        if (catalog->copied == catalog->records[catalog->cursor].fields[TB_SYMBOL_INDEX_LINKAGE].text.bytes) {
            catalog->name_used += catalog->copied;
            catalog->copied = 0;
            ++catalog->cursor;
        }
        catalog->phase = CATALOG_REQUEST_NAME;
    }
}


static void build_index(TbSymbolElfCatalog_t *catalog)
{
    catalog->index = tb_symbol_index_create((TbSymbolIndexRequest_t) {
        .capture      = catalog->request.capture,
        .origin       = catalog->request.origin,
        .origin_path  = catalog->request.origin_path,
        .records      = catalog->records,
        .count        = catalog->count,
        .record_limit = catalog->request.entry_limit
    }, catalog->index_account);
    if (!catalog->index) {
        fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
        return;
    }
    catalog->phase = CATALOG_INDEX;
}


static void release_scratch(TbSymbolElfCatalog_t *catalog)
{
    tb_symbol_file_destroy(catalog->file);
    catalog->file = NULL;
    free(catalog->records);
    free(catalog->offsets);
    free(catalog->names);
    catalog->records = NULL;
    catalog->offsets = NULL;
    catalog->names   = NULL;
    (void)tb_symbol_budget_release(catalog->construction, catalog->array_allocation);
    (void)tb_symbol_budget_release(catalog->construction, catalog->name_allocation);
    catalog->array_allocation = 0;
    catalog->name_allocation  = 0;
}


static bool index_step(TbSymbolElfCatalog_t *catalog, size_t max_bytes)
{
    uint64_t before = tb_symbol_index_progress(catalog->index);
    TbSymbolOutcome_e outcome = tb_symbol_index_step(catalog->index, max_bytes);
    if (outcome == TB_SYMBOL_SUCCESS) {
        release_scratch(catalog);
        catalog->outcome = TB_SYMBOL_SUCCESS;
    } else if (outcome != TB_SYMBOL_PENDING) {
        fail(catalog, outcome, TB_SYMBOL_ELF_CATALOG_INDEX);
    }

    return outcome != TB_SYMBOL_PENDING || before != tb_symbol_index_progress(catalog->index);
}


TbSymbolOutcome_e tb_symbol_elf_catalog_step(TbSymbolElfCatalog_t *catalog, size_t max_bytes)
{
    if (!catalog || max_bytes < 64 || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_MALFORMED;
    if (catalog->outcome != TB_SYMBOL_PENDING)
        return catalog->outcome;

    bool progressed = true;
    switch (catalog->phase) {
        case CATALOG_PREFLIGHT:        preflight(catalog); break;
        case CATALOG_ALLOCATE_RECORDS: allocate_records(catalog); break;
        case CATALOG_SELECT:           select_table(catalog); break;
        case CATALOG_DECODE:           progressed = decode(catalog, max_bytes); break;
        case CATALOG_COLLECT:          collect(catalog); break;
        case CATALOG_ALLOCATE_NAMES:   allocate_names(catalog); break;
        case CATALOG_REQUEST_NAME:     request_name(catalog, max_bytes); break;
        case CATALOG_READ_NAME:        progressed = read_name(catalog, max_bytes); break;
        case CATALOG_COPY_NAME:        copy_name(catalog, max_bytes); break;
        case CATALOG_BUILD_INDEX:      build_index(catalog); break;
        case CATALOG_INDEX:            progressed = index_step(catalog, max_bytes); break;
    }
    if (progressed) {
        if (catalog->progress == UINT64_MAX)
            fail(catalog, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_ELF_CATALOG_RESOURCE);
        else
            ++catalog->progress;
    }

    return catalog->outcome;
}


bool tb_symbol_elf_catalog_coverage(const TbSymbolElfCatalog_t *catalog,
    TbSymbolElfCatalogCoverage_t *coverage)
{
    if (!catalog || catalog->outcome != TB_SYMBOL_SUCCESS || !coverage)
        return false;

    *coverage = catalog->coverage;

    return true;
}


TbSymbolIndex_t *tb_symbol_elf_catalog_take_index(TbSymbolElfCatalog_t *catalog)
{
    if (!catalog || catalog->outcome != TB_SYMBOL_SUCCESS)
        return NULL;

    TbSymbolIndex_t *index = catalog->index;
    catalog->index = NULL;

    return index;
}


TbSymbolElfCatalogFailure_t tb_symbol_elf_catalog_failure(const TbSymbolElfCatalog_t *catalog)
{
    return catalog ? catalog->failure : (TbSymbolElfCatalogFailure_t) {0};
}


bool tb_symbol_elf_catalog_cancel(TbSymbolElfCatalog_t *catalog)
{
    if (!catalog || catalog->outcome != TB_SYMBOL_PENDING)
        return false;

    catalog->outcome = TB_SYMBOL_CANCELLED;

    return true;
}


uint64_t tb_symbol_elf_catalog_progress(const TbSymbolElfCatalog_t *catalog)
{
    return catalog ? catalog->progress : 0;
}


void tb_symbol_elf_catalog_destroy(TbSymbolElfCatalog_t *catalog)
{
    if (!catalog)
        return;

    TbSymbolBudget_t *construction = catalog->construction;
    tb_symbol_symbols_destroy(catalog->symbols);
    tb_symbol_index_destroy(catalog->index);
    release_scratch(catalog);
    free(catalog);
    (void)tb_symbol_budget_release(construction, sizeof(TbSymbolElfCatalog_t));
}
