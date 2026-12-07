#include "symbol/dwarf_catalog.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    TbSymbolIndexSource_t *sources;
    unsigned char         *text;
    size_t                 allocation;
} CatalogRecord_t;

typedef enum {
    CATALOG_PREFLIGHT,
    CATALOG_ALLOCATE,
    CATALOG_SELECT,
    CATALOG_SEMANTICS,
    CATALOG_NAMES,
    CATALOG_SOURCE,
    CATALOG_COUNT_PATHS,
    CATALOG_ALLOCATE_TEXT,
    CATALOG_COPY_NAMES,
    CATALOG_COPY_PATHS,
    CATALOG_RETIRE_CHILDREN,
    CATALOG_BUILD_INDEX,
    CATALOG_INDEX,
    CATALOG_RETIRE_RECORDS,
    CATALOG_FINISH
} DwarfCatalogPhase_e;

struct tb_symbol_dwarf_catalog {
    TbSymbolDwarfCatalogRequest_t   request;
    TbSymbolBudget_t               *construction;
    TbSymbolBudget_t               *index_account;
    TbSymbolArtifactCapture_t       capture;
    TbSymbolDwarfCatalogCoverage_t  coverage;
    TbSymbolDwarfCatalogFailure_t   failure;
    TbSymbolDwarfSourceView_t       unit;
    TbSymbolDwarfSemantics_t       *semantics;
    TbSymbolDwarfSemanticView_t     semantic;
    TbSymbolDwarfNames_t           *names;
    TbSymbolDwarfNamesView_t        name;
    TbSymbolDwarfProvenance_t      *provenance;
    TbSymbolDwarfProvenanceView_t   source;
    TbSymbolIndex_t                *index;
    TbSymbolIndexRecord_t          *records;
    CatalogRecord_t                *owned;
    size_t                          allocation;
    size_t                          capacity;
    size_t                          unit_index;
    uint64_t                        die;
    size_t                          count;
    size_t                          owned_count;
    size_t                          retiring_record;
    size_t                          path_count;
    size_t                          text_bytes;
    size_t                          text_used;
    size_t                          candidate;
    size_t                          derivation;
    size_t                          path;
    size_t                          copied;
    unsigned                        field;
    uint64_t                        progress;
    DwarfCatalogPhase_e             phase;
    TbSymbolDwarfCatalogStatus_e    status;
    bool                            have_unit;
    bool                            source_available;
    bool                            retiring;
};

static bool same_capture(TbSymbolArtifactCapture_t left, TbSymbolArtifactCapture_t right)
{
    return left.context == right.context && left.revision == right.revision &&
        left.content == right.content && left.content_revision == right.content_revision &&
        left.slot == right.slot && left.backing.bytes == right.backing.bytes &&
        left.backing.key.device == right.backing.key.device &&
        left.backing.key.inode == right.backing.key.inode;
}


static bool dependencies(const TbSymbolDwarfCatalog_t *catalog)
{
    TbSymbolArtifactCapture_t capture;
    return tb_symbol_dwarf_sources_capture(catalog->request.provenance.metadata.sources, &capture) &&
        same_capture(capture, catalog->capture);
}


static void fail(TbSymbolDwarfCatalog_t *catalog, TbSymbolDwarfCatalogStatus_e status,
    TbSymbolDwarfCatalogStage_e stage)
{
    catalog->status        = status;
    catalog->failure.stage = stage;
}


static void *allocate(TbSymbolDwarfCatalog_t *catalog, size_t count, size_t stride, size_t *charge)
{
    if (!count || !stride || count > (SIZE_MAX - *charge) / stride)
        return NULL;

    size_t bytes = count * stride;
    if (!tb_symbol_budget_reserve(catalog->construction, bytes))
        return NULL;

    *charge += bytes;
    return calloc(count, stride);
}


TbSymbolDwarfCatalog_t *tb_symbol_dwarf_catalog_create(TbSymbolDwarfCatalogRequest_t request,
    TbSymbolDwarfCatalogBudgets_t budgets)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSourceCoverage_t coverage;
    const TbSymbolDwarfNamesRequest_t *metadata = &request.provenance.metadata;
    const TbSymbolSectionsView_t *directory = &metadata->directory;
    if (!budgets.construction || !budgets.index || metadata->semantics || !request.entry_limit ||
        !request.limits.scope_nodes || !request.limits.scope_edges || !request.limits.relationship_nodes ||
        !request.limits.inline_facts || (request.association_count && !request.associations) ||
        request.association_count > SIZE_MAX / sizeof(*request.associations) || metadata->descriptor < 0 ||
        !metadata->text_bytes || !request.provenance.path_bytes || !request.provenance.line_entries ||
        !request.provenance.line_fields || !request.provenance.line_rows || !request.provenance.line_files ||
        (request.origin_path.bytes && !request.origin_path.data) ||
        (request.provenance.image_directory.bytes && !request.provenance.image_directory.data) ||
        (request.origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY &&
         request.origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION) ||
        !tb_symbol_dwarf_sources_capture(metadata->sources, &capture) ||
        !tb_symbol_dwarf_sources_coverage(metadata->sources, &coverage) ||
        !directory->header || !directory->layout || !directory->entries ||
        directory->count != directory->layout->sections.count ||
        directory->backing.bytes != capture.backing.bytes ||
        directory->backing.key.device != capture.backing.key.device ||
        directory->backing.key.inode != capture.backing.key.inode) {
        return NULL;
    }
    uint64_t roles[] = {request.provenance.line_section, metadata->string_section,
        metadata->line_string_section, metadata->offset_section};
    for (size_t i = 0; i < sizeof(roles) / sizeof(*roles); ++i) {
        if (roles[i] != UINT64_MAX && (!roles[i] || roles[i] >= directory->count))
            return NULL;
    }
    if (!tb_symbol_budget_reserve(budgets.construction, sizeof(TbSymbolDwarfCatalog_t)))
        return NULL;

    TbSymbolDwarfCatalog_t *catalog = calloc(1, sizeof(*catalog));
    if (!catalog) {
        (void)tb_symbol_budget_release(budgets.construction, sizeof(TbSymbolDwarfCatalog_t));
        return NULL;
    }
    catalog->request          = request;
    catalog->construction     = budgets.construction;
    catalog->index_account    = budgets.index;
    catalog->capture          = capture;
    catalog->coverage.sources = coverage;

    return catalog;
}


static bool next_die(TbSymbolDwarfCatalog_t *catalog)
{
    if (catalog->unit_index >= catalog->coverage.sources.units)
        return false;
    if (!catalog->have_unit) {
        if (!tb_symbol_dwarf_sources_unit(catalog->request.provenance.metadata.sources,
                catalog->unit_index, &catalog->unit)) {
            fail(catalog, TB_SYMBOL_DWARF_CATALOG_INVALID, TB_SYMBOL_DWARF_CATALOG_PREFLIGHT);
            return false;
        }
        catalog->have_unit = true;
        return false;
    }
    if (catalog->unit.availability != TB_SYMBOL_SOURCE_AVAILABLE ||
        catalog->die >= catalog->unit.tree.count) {
        ++catalog->unit_index;
        catalog->have_unit = false;
        catalog->die = 0;
        return false;
    }

    return true;
}


static void preflight(TbSymbolDwarfCatalog_t *catalog)
{
    if (catalog->coverage.sources.dependent_units) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_DEPENDENCY, TB_SYMBOL_DWARF_CATALOG_PREFLIGHT);
        return;
    }
    if (catalog->unit_index == catalog->coverage.sources.units) {
        catalog->phase = CATALOG_ALLOCATE;
        return;
    }
    if (!next_die(catalog))
        return;

    uint64_t tag = catalog->unit.tree.entries[catalog->die++].tag;
    if (tag == 0x1d)
        ++catalog->coverage.inline_instances;
    if (tag != 0x2e && tag != 0x34)
        return;

    if (catalog->capacity == catalog->request.entry_limit) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_PREFLIGHT);
        return;
    }
    ++catalog->capacity;
}


static void allocate_records(TbSymbolDwarfCatalog_t *catalog)
{
    if (catalog->capacity) {
        catalog->records = allocate(catalog, catalog->capacity, sizeof(*catalog->records),
            &catalog->allocation);
        catalog->owned = allocate(catalog, catalog->capacity, sizeof(*catalog->owned), &catalog->allocation);
        if (!catalog->records || !catalog->owned) {
            fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ALLOCATION);
            return;
        }
    }
    catalog->coverage.candidates = catalog->capacity;
    catalog->unit_index = 0;
    catalog->die        = 0;
    catalog->have_unit  = false;
    catalog->phase      = CATALOG_SELECT;
}


static void select_record(TbSymbolDwarfCatalog_t *catalog)
{
    if (catalog->unit_index == catalog->coverage.sources.units) {
        catalog->phase = CATALOG_BUILD_INDEX;
        return;
    }
    if (!next_die(catalog))
        return;

    const TbSymbolDieEntry_t *entry = &catalog->unit.tree.entries[catalog->die++];
    if (entry->tag != 0x2e && entry->tag != 0x34)
        return;

    catalog->failure.record = (TbSymbolReferenceTarget_t) {
        .backing       = catalog->capture.backing,
        .section_index = catalog->unit.tree.section_index,
        .unit_offset   = catalog->unit.tree.unit_offset,
        .record_offset = entry->offset,
        .entry_index   = UINT64_MAX
    };
    catalog->semantics = tb_symbol_dwarf_semantics_create((TbSymbolDwarfSemanticsRequest_t) {
        .sources           = catalog->request.provenance.metadata.sources,
        .selected          = catalog->failure.record,
        .associations      = catalog->request.associations,
        .association_count = catalog->request.association_count,
        .limits            = catalog->request.limits
    }, catalog->construction);
    if (!catalog->semantics) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ALLOCATION);
        return;
    }
    catalog->phase = CATALOG_SEMANTICS;
}


static void semantics(TbSymbolDwarfCatalog_t *catalog)
{
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(catalog->semantics, 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status == TB_SYMBOL_SEMANTIC_UNSUPPORTED) {
        ++catalog->coverage.unsupported_records;
        catalog->phase = CATALOG_RETIRE_CHILDREN;
        return;
    }
    if (status != TB_SYMBOL_SEMANTIC_READY ||
        !tb_symbol_dwarf_semantics_view(catalog->semantics, &catalog->semantic)) {
        catalog->failure.semantic_status = status;
        catalog->failure.semantics       = tb_symbol_dwarf_semantics_failure(catalog->semantics);
        fail(catalog, status == TB_SYMBOL_SEMANTIC_DEPENDENCY ? TB_SYMBOL_DWARF_CATALOG_DEPENDENCY :
            status == TB_SYMBOL_SEMANTIC_CONFLICT ? TB_SYMBOL_DWARF_CATALOG_CONFLICT :
            status == TB_SYMBOL_SEMANTIC_RESOURCE ? TB_SYMBOL_DWARF_CATALOG_RESOURCE :
            status == TB_SYMBOL_SEMANTIC_INVALID ? TB_SYMBOL_DWARF_CATALOG_INVALID :
            TB_SYMBOL_DWARF_CATALOG_MALFORMED, TB_SYMBOL_DWARF_CATALOG_SEMANTICS);
        return;
    }
    if (catalog->semantic.entity.kind == TB_SYMBOL_ENTITY_DATA &&
        catalog->semantic.locality.value != TB_SYMBOL_SCOPE_NONLOCAL) {
        ++catalog->coverage.local_data;
        catalog->phase = CATALOG_RETIRE_CHILDREN;
        return;
    }
    if ((catalog->semantic.entity.kind != TB_SYMBOL_ENTITY_FUNCTION &&
         catalog->semantic.entity.kind != TB_SYMBOL_ENTITY_DATA) ||
        (catalog->semantic.role != TB_SYMBOL_ROLE_DEFINITION &&
         catalog->semantic.role != TB_SYMBOL_ROLE_DECLARATION) ||
        catalog->count >= catalog->capacity) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_INVALID, TB_SYMBOL_DWARF_CATALOG_SEMANTICS);
        return;
    }

    catalog->owned_count = catalog->count + 1;
    TbSymbolDwarfNamesRequest_t request = catalog->request.provenance.metadata;
    request.semantics = catalog->semantics;
    catalog->names = tb_symbol_dwarf_names_create(request, catalog->construction);
    if (!catalog->names) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ALLOCATION);
        return;
    }
    catalog->phase = CATALOG_NAMES;
}


static bool names(TbSymbolDwarfCatalog_t *catalog, size_t max_bytes)
{
    uint64_t before = tb_symbol_dwarf_names_progress(catalog->names);
    TbSymbolDwarfNamesStatus_e status = tb_symbol_dwarf_names_step(catalog->names, max_bytes);
    if (status == TB_SYMBOL_DWARF_NAMES_PENDING)
        return before != tb_symbol_dwarf_names_progress(catalog->names);
    if (status == TB_SYMBOL_DWARF_NAMES_UNSUPPORTED) {
        ++catalog->coverage.unsupported_records;
        catalog->phase = CATALOG_RETIRE_CHILDREN;
        return true;
    }
    if ((status != TB_SYMBOL_DWARF_NAMES_READY && status != TB_SYMBOL_DWARF_NAMES_PARTIAL) ||
        !tb_symbol_dwarf_names_view(catalog->names, &catalog->name)) {
        catalog->failure.name_status = status;
        catalog->failure.names       = tb_symbol_dwarf_names_failure(catalog->names);
        fail(catalog, status == TB_SYMBOL_DWARF_NAMES_DEPENDENCY ? TB_SYMBOL_DWARF_CATALOG_DEPENDENCY :
            status == TB_SYMBOL_DWARF_NAMES_CONFLICT ? TB_SYMBOL_DWARF_CATALOG_CONFLICT :
            status == TB_SYMBOL_DWARF_NAMES_RESOURCE ? TB_SYMBOL_DWARF_CATALOG_RESOURCE :
            status == TB_SYMBOL_DWARF_NAMES_OPERATIONAL ? TB_SYMBOL_DWARF_CATALOG_OPERATIONAL :
            status == TB_SYMBOL_DWARF_NAMES_INVALID ? TB_SYMBOL_DWARF_CATALOG_INVALID :
            TB_SYMBOL_DWARF_CATALOG_MALFORMED, TB_SYMBOL_DWARF_CATALOG_NAMES);
        return true;
    }
    if (status == TB_SYMBOL_DWARF_NAMES_PARTIAL)
        ++catalog->coverage.partial_names;

    catalog->text_bytes = 0;
    TbSymbolIndexText_t fields[] = {catalog->name.name, catalog->name.qualified, catalog->name.linkage};
    for (unsigned i = 0; i < 3; ++i) {
        if (fields[i].text.bytes > SIZE_MAX - catalog->text_bytes) {
            fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ADOPTION);
            return true;
        }
        catalog->text_bytes += fields[i].text.bytes;
    }

    TbSymbolDwarfProvenanceRequest_t request = catalog->request.provenance;
    request.metadata.semantics = catalog->semantics;
    catalog->provenance = tb_symbol_dwarf_provenance_create(request, catalog->construction);
    if (!catalog->provenance) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ALLOCATION);
        return true;
    }
    catalog->source_available = false;
    catalog->path_count       = 0;
    catalog->candidate        = 0;
    catalog->derivation       = 0;
    catalog->phase            = CATALOG_SOURCE;

    return true;
}


static bool source(TbSymbolDwarfCatalog_t *catalog, size_t max_bytes)
{
    uint64_t before = tb_symbol_dwarf_provenance_progress(catalog->provenance);
    TbSymbolDwarfProvenanceStatus_e status = tb_symbol_dwarf_provenance_step(catalog->provenance, max_bytes);
    if (status == TB_SYMBOL_PROVENANCE_PENDING)
        return before != tb_symbol_dwarf_provenance_progress(catalog->provenance);
    if (status == TB_SYMBOL_PROVENANCE_UNSUPPORTED) {
        ++catalog->coverage.partial_sources;
        catalog->records[catalog->count].source_incomplete = true;
        catalog->phase = CATALOG_ALLOCATE_TEXT;
        return true;
    }
    if ((status != TB_SYMBOL_PROVENANCE_READY && status != TB_SYMBOL_PROVENANCE_PARTIAL &&
         status != TB_SYMBOL_PROVENANCE_ABSENT) ||
        !tb_symbol_dwarf_provenance_view(catalog->provenance, &catalog->source)) {
        catalog->failure.source_status = status;
        catalog->failure.source        = tb_symbol_dwarf_provenance_failure(catalog->provenance);
        fail(catalog, status == TB_SYMBOL_PROVENANCE_DEPENDENCY ? TB_SYMBOL_DWARF_CATALOG_DEPENDENCY :
            status == TB_SYMBOL_PROVENANCE_CONFLICT ? TB_SYMBOL_DWARF_CATALOG_CONFLICT :
            status == TB_SYMBOL_PROVENANCE_RESOURCE ? TB_SYMBOL_DWARF_CATALOG_RESOURCE :
            status == TB_SYMBOL_PROVENANCE_OPERATIONAL ? TB_SYMBOL_DWARF_CATALOG_OPERATIONAL :
            status == TB_SYMBOL_PROVENANCE_INVALID ? TB_SYMBOL_DWARF_CATALOG_INVALID :
            TB_SYMBOL_DWARF_CATALOG_MALFORMED, TB_SYMBOL_DWARF_CATALOG_SOURCE);
        return true;
    }
    if (status == TB_SYMBOL_PROVENANCE_PARTIAL) {
        ++catalog->coverage.partial_sources;
        catalog->records[catalog->count].source_incomplete = true;
    }
    catalog->source_available = true;
    catalog->phase            = CATALOG_COUNT_PATHS;

    return true;
}


static bool next_path(TbSymbolDwarfCatalog_t *catalog, TbSymbolDwarfProvenanceCandidate_t *candidate)
{
    if (catalog->candidate == catalog->source.candidates)
        return false;
    if (!tb_symbol_dwarf_provenance_candidate(catalog->provenance, catalog->candidate, candidate)) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_INVALID, TB_SYMBOL_DWARF_CATALOG_ADOPTION);
        return false;
    }
    if (!candidate->context_available || catalog->derivation == candidate->context.count) {
        ++catalog->candidate;
        catalog->derivation = 0;
        return false;
    }

    return true;
}


static void count_paths(TbSymbolDwarfCatalog_t *catalog)
{
    if (catalog->candidate == catalog->source.candidates) {
        catalog->phase = CATALOG_ALLOCATE_TEXT;
        return;
    }
    TbSymbolDwarfProvenanceCandidate_t candidate;
    if (!next_path(catalog, &candidate))
        return;
    const TbSymbolSourcePathView_t *path = &candidate.context.candidates[catalog->derivation++].path;
    if (catalog->path_count == UINT32_MAX || path->recorded_bytes > SIZE_MAX - catalog->text_bytes) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ADOPTION);
        return;
    }
    ++catalog->path_count;
    catalog->text_bytes += path->recorded_bytes;
}


static TbSymbolRecordId_t physical_id(const TbSymbolDwarfCatalog_t *catalog, TbSymbolReferenceTarget_t record)
{
    return (TbSymbolRecordId_t) {
        .content_id    = catalog->capture.content,
        .kind          = TB_SYMBOL_RECORD_DIE,
        .section_index = record.section_index,
        .unit_offset   = record.unit_offset,
        .record_offset = record.record_offset
    };
}


static void allocate_text(TbSymbolDwarfCatalog_t *catalog)
{
    CatalogRecord_t *owner = &catalog->owned[catalog->count];
    if (catalog->text_bytes) {
        owner->text = allocate(catalog, catalog->text_bytes, 1, &owner->allocation);
        if (!owner->text) {
            fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ALLOCATION);
            return;
        }
    }
    if (catalog->path_count) {
        owner->sources = allocate(catalog, catalog->path_count, sizeof(*owner->sources), &owner->allocation);
        if (!owner->sources) {
            fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ALLOCATION);
            return;
        }
    }
    TbSymbolIndexRecord_t *record = &catalog->records[catalog->count];
    record->identity     = physical_id(catalog, catalog->semantic.selected);
    record->kind         = catalog->semantic.entity.kind;
    record->role         = catalog->semantic.role;
    record->sources      = owner->sources;
    record->source_count = catalog->path_count;
    catalog->field       = 0;
    catalog->text_used   = 0;
    catalog->copied      = 0;
    catalog->phase       = CATALOG_COPY_NAMES;
}


static void copy_names(TbSymbolDwarfCatalog_t *catalog, size_t max_bytes)
{
    if (catalog->field == 3) {
        catalog->candidate  = 0;
        catalog->derivation = 0;
        catalog->path       = 0;
        catalog->phase      = CATALOG_COPY_PATHS;
        return;
    }
    CatalogRecord_t *owner = &catalog->owned[catalog->count];
    TbSymbolIndexText_t fields[] = {catalog->name.name, catalog->name.qualified, catalog->name.linkage};
    TbSymbolIndexText_t *field = &catalog->records[catalog->count].fields[catalog->field];
    TbSymbolIndexText_t input = fields[catalog->field];
    if (!catalog->copied)
        *field = input;
    size_t remaining = input.text.bytes - catalog->copied;
    size_t bytes = remaining < max_bytes ? remaining : max_bytes;
    if (bytes)
        memcpy(owner->text + catalog->text_used + catalog->copied, input.text.data + catalog->copied, bytes);
    catalog->copied += bytes;
    if (catalog->copied == input.text.bytes) {
        field->text.data = input.text.bytes ? owner->text + catalog->text_used : NULL;
        catalog->text_used += input.text.bytes;
        catalog->copied = 0;
        ++catalog->field;
    }
}


static void finish_record(TbSymbolDwarfCatalog_t *catalog)
{
    const TbSymbolIndexRecord_t *record = &catalog->records[catalog->count];
    if (catalog->path != catalog->path_count || catalog->text_used != catalog->text_bytes ||
        catalog->count >= catalog->capacity) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_INVALID, TB_SYMBOL_DWARF_CATALOG_ADOPTION);
        return;
    }
    if (catalog->path_count > SIZE_MAX - catalog->coverage.source_derivations) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_ADOPTION);
        return;
    }
    if (record->kind == TB_SYMBOL_ENTITY_FUNCTION)
        ++catalog->coverage.functions;
    else
        ++catalog->coverage.nonlocal_data;
    if (record->role == TB_SYMBOL_ROLE_DEFINITION)
        ++catalog->coverage.definitions;
    else
        ++catalog->coverage.declarations;
    catalog->coverage.source_derivations += catalog->path_count;
    ++catalog->count;
    catalog->phase = CATALOG_RETIRE_CHILDREN;
}


static void copy_paths(TbSymbolDwarfCatalog_t *catalog, size_t max_bytes)
{
    if (!catalog->source_available || catalog->candidate == catalog->source.candidates) {
        finish_record(catalog);
        return;
    }
    TbSymbolDwarfProvenanceCandidate_t candidate;
    if (!next_path(catalog, &candidate))
        return;
    if (catalog->path >= catalog->path_count) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_INVALID, TB_SYMBOL_DWARF_CATALOG_ADOPTION);
        return;
    }

    TbSymbolSourcePathView_t path = candidate.context.candidates[catalog->derivation].path;
    CatalogRecord_t *owner = &catalog->owned[catalog->count];
    TbSymbolIndexSource_t *destination = &owner->sources[catalog->path];
    bool coordinates = candidate.coordinate_status == TB_SYMBOL_SOURCE_PREPARE_READY;
    if (!catalog->copied) {
        *destination = (TbSymbolIndexSource_t) {
            .path = {
                .text = {
                    .data  = owner->text + catalog->text_used,
                    .bytes = path.recorded_bytes
                },
                .available = true
            },
            .owner      = physical_id(catalog, candidate.owner),
            .line       = coordinates ? candidate.coordinates.line.value : 0,
            .column     = coordinates && candidate.coordinates.column_available ?
                candidate.coordinates.column.value : 0,
            .derivation = (unsigned)catalog->derivation,
            .has_line   = coordinates,
            .has_column = coordinates && candidate.coordinates.column_available,
            .ambiguous  = candidate.context.selected == SIZE_MAX || !coordinates ||
                catalog->source.candidates > 1
        };
    }
    size_t remaining = path.recorded_bytes - catalog->copied;
    size_t bytes = remaining < max_bytes ? remaining : max_bytes;
    if (bytes)
        memcpy(owner->text + catalog->text_used + catalog->copied, path.recorded + catalog->copied, bytes);
    catalog->copied += bytes;
    if (catalog->copied != path.recorded_bytes)
        return;
    catalog->text_used += path.recorded_bytes;
    catalog->copied = 0;
    ++catalog->derivation;
    ++catalog->path;
    if (catalog->source.candidates == 1 && candidate.context.selected != SIZE_MAX && coordinates) {
        TbSymbolIndexRecord_t *record = &catalog->records[catalog->count];
        record->line       = candidate.coordinates.line.value;
        record->has_line   = true;
        record->has_column = candidate.coordinates.column_available;
        record->column     = record->has_column ? candidate.coordinates.column.value : 0;
    }
}


static bool retire_children(TbSymbolDwarfCatalog_t *catalog)
{
    if (catalog->provenance) {
        if (tb_symbol_dwarf_provenance_discard(catalog->provenance))
            catalog->provenance = NULL;
        return false;
    }
    if (catalog->names) {
        if (tb_symbol_dwarf_names_discard(catalog->names))
            catalog->names = NULL;
        return false;
    }
    if (catalog->semantics) {
        if (tb_symbol_dwarf_semantics_discard(catalog->semantics))
            catalog->semantics = NULL;
        return false;
    }

    return true;
}


static void build_index(TbSymbolDwarfCatalog_t *catalog)
{
    catalog->index = tb_symbol_index_create((TbSymbolIndexRequest_t) {
        .capture      = catalog->capture,
        .origin       = catalog->request.origin,
        .origin_path  = catalog->request.origin_path,
        .records      = catalog->records,
        .count        = catalog->count,
        .record_limit = catalog->request.entry_limit
    }, catalog->index_account);
    if (!catalog->index) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_INDEX);
        return;
    }
    catalog->phase = CATALOG_INDEX;
}


static void retire_record(TbSymbolDwarfCatalog_t *catalog)
{
    CatalogRecord_t *owner = &catalog->owned[catalog->retiring_record++];
    free(owner->sources);
    free(owner->text);
    (void)tb_symbol_budget_release(catalog->construction, owner->allocation);
}


TbSymbolDwarfCatalogStatus_e tb_symbol_dwarf_catalog_step(TbSymbolDwarfCatalog_t *catalog, size_t max_bytes)
{
    if (!catalog || catalog->retiring || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_DWARF_CATALOG_INVALID;
    if (!dependencies(catalog)) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_DEPENDENCY, TB_SYMBOL_DWARF_CATALOG_CAPTURE);
        return catalog->status;
    }
    if (catalog->status != TB_SYMBOL_DWARF_CATALOG_PENDING)
        return catalog->status;
    if (catalog->progress == UINT64_MAX) {
        fail(catalog, TB_SYMBOL_DWARF_CATALOG_RESOURCE, TB_SYMBOL_DWARF_CATALOG_PREFLIGHT);
        return catalog->status;
    }

    bool advanced = true;
    switch (catalog->phase) {
    case CATALOG_PREFLIGHT: preflight(catalog); break;
    case CATALOG_ALLOCATE: allocate_records(catalog); break;
    case CATALOG_SELECT: select_record(catalog); break;
    case CATALOG_SEMANTICS: semantics(catalog); break;
    case CATALOG_NAMES: advanced = names(catalog, max_bytes); break;
    case CATALOG_SOURCE: advanced = source(catalog, max_bytes); break;
    case CATALOG_COUNT_PATHS: count_paths(catalog); break;
    case CATALOG_ALLOCATE_TEXT: allocate_text(catalog); break;
    case CATALOG_COPY_NAMES: copy_names(catalog, max_bytes); break;
    case CATALOG_COPY_PATHS: copy_paths(catalog, max_bytes); break;
    case CATALOG_RETIRE_CHILDREN:
        if (retire_children(catalog))
            catalog->phase = CATALOG_SELECT;
        break;
    case CATALOG_BUILD_INDEX: build_index(catalog); break;
    case CATALOG_INDEX:
        catalog->failure.index = tb_symbol_index_step(catalog->index, max_bytes);
        if (catalog->failure.index == TB_SYMBOL_SUCCESS)
            catalog->phase = CATALOG_RETIRE_RECORDS;
        else if (catalog->failure.index != TB_SYMBOL_PENDING)
            fail(catalog, catalog->failure.index == TB_SYMBOL_RESOURCE_FAILURE ?
                TB_SYMBOL_DWARF_CATALOG_RESOURCE : TB_SYMBOL_DWARF_CATALOG_MALFORMED,
                TB_SYMBOL_DWARF_CATALOG_INDEX);
        break;
    case CATALOG_RETIRE_RECORDS:
        if (catalog->retiring_record < catalog->owned_count)
            retire_record(catalog);
        else
            catalog->phase = CATALOG_FINISH;
        break;
    case CATALOG_FINISH:
        free(catalog->records);
        free(catalog->owned);
        catalog->records = NULL;
        catalog->owned = NULL;
        (void)tb_symbol_budget_release(catalog->construction, catalog->allocation);
        catalog->allocation = 0;
        catalog->status = TB_SYMBOL_DWARF_CATALOG_READY;
        break;
    }
    if (advanced)
        ++catalog->progress;

    return catalog->status;
}


bool tb_symbol_dwarf_catalog_coverage(const TbSymbolDwarfCatalog_t *catalog,
    TbSymbolDwarfCatalogCoverage_t *coverage)
{
    if (!catalog || !coverage || catalog->retiring || catalog->status != TB_SYMBOL_DWARF_CATALOG_READY ||
        !dependencies(catalog)) {
        return false;
    }
    *coverage = catalog->coverage;

    return true;
}


TbSymbolIndex_t *tb_symbol_dwarf_catalog_take_index(TbSymbolDwarfCatalog_t *catalog)
{
    if (!catalog || catalog->retiring || catalog->status != TB_SYMBOL_DWARF_CATALOG_READY ||
        !dependencies(catalog)) {
        return NULL;
    }
    TbSymbolIndex_t *index = catalog->index;
    catalog->index = NULL;

    return index;
}


TbSymbolDwarfCatalogFailure_t tb_symbol_dwarf_catalog_failure(const TbSymbolDwarfCatalog_t *catalog)
{
    return catalog ? catalog->failure : (TbSymbolDwarfCatalogFailure_t) {0};
}


bool tb_symbol_dwarf_catalog_cancel(TbSymbolDwarfCatalog_t *catalog)
{
    if (!catalog || catalog->retiring || catalog->status != TB_SYMBOL_DWARF_CATALOG_PENDING)
        return false;
    catalog->status = TB_SYMBOL_DWARF_CATALOG_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_catalog_progress(const TbSymbolDwarfCatalog_t *catalog)
{
    return catalog ? catalog->progress : 0;
}


bool tb_symbol_dwarf_catalog_discard(TbSymbolDwarfCatalog_t *catalog)
{
    if (!catalog)
        return true;

    catalog->retiring = true;
    if (catalog->index) {
        tb_symbol_index_destroy(catalog->index);
        catalog->index = NULL;
        return false;
    }
    if (!retire_children(catalog))
        return false;
    if (catalog->retiring_record < catalog->owned_count) {
        retire_record(catalog);
        return false;
    }
    free(catalog->records);
    free(catalog->owned);
    (void)tb_symbol_budget_release(catalog->construction, catalog->allocation + sizeof(*catalog));
    free(catalog);

    return true;
}
