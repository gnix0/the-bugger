#include "symbol/dwarf_sources.h"

#include <elf.h>
#include <stdlib.h>

typedef struct {
    TbSymbolDwarfSourceSelection_t    selection;
    TbSymbolUnits_t                 *owner;
    TbSymbolDwarfSourceAvailability_e availability;
    size_t                           first_unit;
    size_t                           unit_count;
} SourceScope_t;

typedef struct {
    TbSymbolDies_t                  *owner;
    TbSymbolDwarfSourceAvailability_e availability;
    TbSymbolDwarfSourceReason_e       reason;
    size_t                           abbreviation;
    size_t                           scope_index;
    uint64_t                         unit_index;
} SourceUnit_t;

typedef struct {
    TbSymbolAbbrev_t  *owner;
    uint64_t          section;
    uint64_t          offset;
    unsigned          version;
    TbSymbolOutcome_e outcome;
} SourceAbbrev_t;

typedef enum {
    SOURCES_ALLOCATE_SCOPES,
    SOURCES_SELECTIONS,
    SOURCES_NEW_HEADERS,
    SOURCES_HEADERS,
    SOURCES_ALLOCATE_UNITS,
    SOURCES_NEW_UNIT,
    SOURCES_FIND_ABBREV,
    SOURCES_ABBREV,
    SOURCES_NEW_DIES,
    SOURCES_DIES
} SourcesPhase_e;

typedef enum {
    LOOKUP_SCOPE,
    LOOKUP_UNIT,
    LOOKUP_DIE,
    LOOKUP_TYPE
} LookupPhase_e;

struct tb_symbol_dwarf_sources {
    TbSymbolDwarfSourcesRequest_t  request;
    TbSymbolBudget_t             *cache;
    SourceScope_t               *scopes;
    TbSymbolUnitsView_t          *headers;
    SourceUnit_t                *units;
    SourceAbbrev_t              *abbreviations;
    TbSymbolDwarfSourceCoverage_t coverage;
    TbSymbolDwarfSourceFailure_t  failure;
    size_t                       scope;
    size_t                       within;
    size_t                       comparing;
    size_t                       abbreviation;
    size_t                       abbreviation_capacity;
    size_t                       scope_allocation;
    size_t                       unit_allocation;
    size_t                       retiring_unit;
    size_t                       retiring_abbreviation;
    size_t                       retiring_scope;
    uint64_t                     progress;
    SourcesPhase_e               phase;
    TbSymbolOutcome_e            outcome;
    bool                         retiring;
};

static bool same_backing(TbSymbolStorageInfo_t left, TbSymbolStorageInfo_t right)
{
    return left.bytes == right.bytes && left.key.device == right.key.device &&
           left.key.inode == right.key.inode;
}


static void fail(TbSymbolDwarfSources_t *sources, TbSymbolOutcome_e outcome,
    TbSymbolDwarfSourceReason_e reason)
{
    sources->outcome             = outcome;
    sources->failure.reason      = reason;
    sources->failure.section     = UINT64_MAX;
    sources->failure.unit_offset = UINT64_MAX;

    if (sources->scopes && sources->scope < sources->request.count)
        sources->failure.section = sources->scopes[sources->scope].selection.section_index;
    if (sources->headers && sources->scope < sources->request.count &&
        sources->within < sources->headers[sources->scope].count) {
        sources->failure.unit_offset = sources->headers[sources->scope].entries[sources->within].offset;
    }
}


TbSymbolDwarfSources_t *tb_symbol_dwarf_sources_create(TbSymbolDwarfSourcesRequest_t request,
    TbSymbolBudget_t *cache)
{
    const TbSymbolSectionsView_t *directory = &request.directory;
    if (!cache || !directory->header || !directory->layout || !directory->entries ||
        request.descriptor < 0 || (request.count && !request.selections) ||
        !request.limits.scopes || !request.limits.units || !request.limits.abbreviations ||
        !request.limits.dies || !request.limits.attributes || request.count > request.limits.scopes ||
        directory->count != directory->layout->sections.count ||
        (directory->header->address_bytes != 4 && directory->header->address_bytes != 8) ||
        (directory->header->object_type != ET_EXEC && directory->header->object_type != ET_DYN) ||
        directory->backing.bytes != directory->header->file_bytes || directory->backing.bytes > INT64_MAX ||
        !same_backing(directory->backing, request.capture.backing) ||
        !request.capture.context || !request.capture.revision || !request.capture.content ||
        !request.capture.content_revision || !request.capture.slot ||
        request.count > SIZE_MAX / (sizeof(SourceScope_t) + sizeof(TbSymbolUnitsView_t))) {
        return NULL;
    }
    if (!tb_symbol_budget_reserve(cache, sizeof(TbSymbolDwarfSources_t)))
        return NULL;

    TbSymbolDwarfSources_t *sources = calloc(1, sizeof(*sources));
    if (!sources) {
        (void)tb_symbol_budget_release(cache, sizeof(TbSymbolDwarfSources_t));
        return NULL;
    }

    sources->cache           = cache;
    sources->request         = request;
    sources->coverage.scopes = request.count;

    return sources;
}


static void allocate_scopes(TbSymbolDwarfSources_t *sources)
{
    size_t count = sources->request.count;
    size_t bytes = count * (sizeof(*sources->scopes) + sizeof(*sources->headers));
    if (!tb_symbol_budget_reserve(sources->cache, bytes)) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }

    sources->scope_allocation = bytes;
    if (count) {
        sources->scopes  = calloc(count, sizeof(*sources->scopes));
        sources->headers = calloc(count, sizeof(*sources->headers));
        if (!sources->scopes || !sources->headers) {
            fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
            return;
        }
    }
    sources->phase = SOURCES_SELECTIONS;
}


static void selection(TbSymbolDwarfSources_t *sources)
{
    if (sources->scope == sources->request.count) {
        sources->scope = 0;
        sources->phase = SOURCES_NEW_HEADERS;
        return;
    }

    TbSymbolDwarfSourceSelection_t current = sources->request.selections[sources->scope];
    sources->scopes[sources->scope].selection = current;
    if (!current.section_index || current.section_index >= sources->request.directory.count ||
        (current.abbrev_section != UINT64_MAX &&
         (!current.abbrev_section || current.abbrev_section >= sources->request.directory.count)) ||
        (current.kind != TB_SYMBOL_DWARF_INFO && current.kind != TB_SYMBOL_DWARF_TYPES)) {
        fail(sources, TB_SYMBOL_MALFORMED, TB_SYMBOL_SOURCE_SELECTION);
        return;
    }
    if (sources->comparing < sources->scope) {
        if (sources->scopes[sources->comparing++].selection.section_index == current.section_index)
            fail(sources, TB_SYMBOL_MALFORMED, TB_SYMBOL_SOURCE_SELECTION);
        return;
    }

    ++sources->scope;
    sources->comparing = 0;
}


static void new_headers(TbSymbolDwarfSources_t *sources)
{
    if (sources->scope == sources->request.count) {
        sources->scope = 0;
        sources->phase = SOURCES_ALLOCATE_UNITS;
        return;
    }

    SourceScope_t *scope = &sources->scopes[sources->scope];
    scope->first_unit = sources->coverage.units;
    sources->headers[sources->scope] = (TbSymbolUnitsView_t) {
        .section_index = scope->selection.section_index,
        .kind          = scope->selection.kind,
        .backing       = sources->request.capture.backing
    };
    scope->owner = tb_symbol_units_create(sources->request.directory, (TbSymbolUnitSelection_t) {
        .section_index = scope->selection.section_index,
        .kind          = scope->selection.kind,
        .descriptor    = sources->request.descriptor
    }, sources->cache);
    if (!scope->owner) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }
    sources->phase = SOURCES_HEADERS;
}


static bool headers_step(TbSymbolDwarfSources_t *sources, size_t max_bytes)
{
    SourceScope_t *scope = &sources->scopes[sources->scope];
    uint64_t before = tb_symbol_units_progress(scope->owner);
    TbSymbolOutcome_e outcome = tb_symbol_units_step(scope->owner, max_bytes);
    TbSymbolUnitsFailure_t failure = tb_symbol_units_failure(scope->owner);
    if (outcome == TB_SYMBOL_SUCCESS) {
        TbSymbolUnitsView_t view;
        (void)tb_symbol_units_view(scope->owner, &view);
        if (view.count > sources->request.limits.units - sources->coverage.units) {
            fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        } else {
            sources->headers[sources->scope] = view;
            scope->unit_count = (size_t)view.count;
            sources->coverage.units += scope->unit_count;
            ++sources->scope;
            sources->phase = SOURCES_NEW_HEADERS;
        }
    } else if (outcome == TB_SYMBOL_UNSUPPORTED && failure.reason == TB_SYMBOL_UNITS_SECTION) {
        scope->availability = TB_SYMBOL_SOURCE_UNSUPPORTED;
        ++sources->coverage.unsupported_scopes;
        ++sources->scope;
        sources->phase = SOURCES_NEW_HEADERS;
    } else if (outcome != TB_SYMBOL_PENDING) {
        sources->failure.headers = failure;
        fail(sources, outcome, TB_SYMBOL_SOURCE_HEADERS);
        sources->failure.unit_offset = failure.unit_offset;
    }

    return outcome != TB_SYMBOL_PENDING || before != tb_symbol_units_progress(scope->owner);
}


static void allocate_units(TbSymbolDwarfSources_t *sources)
{
    size_t units = sources->coverage.units;
    size_t tables = units < sources->request.limits.abbreviations ?
        units : sources->request.limits.abbreviations;
    if (units > SIZE_MAX / sizeof(*sources->units) ||
        tables > (SIZE_MAX - units * sizeof(*sources->units)) / sizeof(*sources->abbreviations)) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }
    size_t bytes = units * sizeof(*sources->units) + tables * sizeof(*sources->abbreviations);
    if (!tb_symbol_budget_reserve(sources->cache, bytes)) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }

    sources->unit_allocation = bytes;
    sources->abbreviation_capacity = tables;
    if (units)
        sources->units = calloc(units, sizeof(*sources->units));
    if (tables)
        sources->abbreviations = calloc(tables, sizeof(*sources->abbreviations));
    if ((units && !sources->units) || (tables && !sources->abbreviations)) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }
    sources->phase = SOURCES_NEW_UNIT;
}


static SourceUnit_t *active_unit(TbSymbolDwarfSources_t *sources)
{
    return &sources->units[sources->scopes[sources->scope].first_unit + sources->within];
}


static void unavailable_unit(TbSymbolDwarfSources_t *sources, TbSymbolDwarfSourceAvailability_e availability,
    TbSymbolDwarfSourceReason_e reason)
{
    SourceUnit_t *unit = active_unit(sources);
    unit->availability = availability;
    unit->reason       = reason;
    if (availability == TB_SYMBOL_SOURCE_DEPENDENCY)
        ++sources->coverage.dependent_units;
    else
        ++sources->coverage.unsupported_units;

    ++sources->within;
    sources->phase = SOURCES_NEW_UNIT;
}


static void new_unit(TbSymbolDwarfSources_t *sources)
{
    if (sources->scope == sources->request.count) {
        sources->outcome = TB_SYMBOL_SUCCESS;
        return;
    }
    if (sources->within == sources->scopes[sources->scope].unit_count) {
        ++sources->scope;
        sources->within = 0;
        return;
    }

    const TbSymbolUnitEntry_t *header = &sources->headers[sources->scope].entries[sources->within];
    active_unit(sources)->scope_index = sources->scope;
    active_unit(sources)->unit_index  = sources->within;
    if (!header->header_available) {
        unavailable_unit(sources, TB_SYMBOL_SOURCE_UNSUPPORTED, TB_SYMBOL_SOURCE_HEADERS);
    } else if (sources->scopes[sources->scope].selection.abbrev_section == UINT64_MAX) {
        unavailable_unit(sources, TB_SYMBOL_SOURCE_DEPENDENCY, TB_SYMBOL_SOURCE_MISSING_ABBREVIATION);
    } else {
        sources->abbreviation = 0;
        sources->phase = SOURCES_FIND_ABBREV;
    }
}


static void find_abbrev(TbSymbolDwarfSources_t *sources)
{
    const TbSymbolDwarfUnit_t *header = &sources->headers[sources->scope].entries[sources->within].header;
    uint64_t section = sources->scopes[sources->scope].selection.abbrev_section;
    if (sources->abbreviation < sources->coverage.abbreviations) {
        SourceAbbrev_t *table = &sources->abbreviations[sources->abbreviation];
        if (table->section == section && table->offset == header->abbrev_offset &&
            table->version == header->version) {
            active_unit(sources)->abbreviation = sources->abbreviation;
            if (table->outcome == TB_SYMBOL_UNSUPPORTED)
                unavailable_unit(sources, TB_SYMBOL_SOURCE_UNSUPPORTED, TB_SYMBOL_SOURCE_ABBREVIATION);
            else
                sources->phase = SOURCES_NEW_DIES;
        } else {
            ++sources->abbreviation;
        }
        return;
    }
    if (sources->coverage.abbreviations == sources->abbreviation_capacity) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }

    SourceAbbrev_t *table = &sources->abbreviations[sources->coverage.abbreviations++];
    table->section = section;
    table->offset  = header->abbrev_offset;
    table->version = header->version;
    table->owner = tb_symbol_abbrev_create(sources->request.directory, (TbSymbolAbbrevSelection_t) {
        .section_index = section,
        .table_offset  = header->abbrev_offset,
        .version       = header->version,
        .descriptor    = sources->request.descriptor
    }, sources->cache);
    if (!table->owner) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }
    active_unit(sources)->abbreviation = sources->abbreviation;
    sources->phase = SOURCES_ABBREV;
}


static bool abbreviation_step(TbSymbolDwarfSources_t *sources, size_t max_bytes)
{
    SourceAbbrev_t *table = &sources->abbreviations[sources->abbreviation];
    uint64_t before = tb_symbol_abbrev_progress(table->owner);
    TbSymbolOutcome_e outcome = tb_symbol_abbrev_step(table->owner, max_bytes);
    TbSymbolAbbrevFailure_t failure = tb_symbol_abbrev_failure(table->owner);
    if (outcome == TB_SYMBOL_SUCCESS) {
        table->outcome = outcome;
        sources->phase = SOURCES_NEW_DIES;
    } else if (outcome == TB_SYMBOL_UNSUPPORTED &&
               (failure.reason == TB_SYMBOL_ABBREV_SECTION || failure.reason == TB_SYMBOL_ABBREV_FORM ||
                failure.reason == TB_SYMBOL_ABBREV_IDENTIFIER)) {
        table->outcome = outcome;
        unavailable_unit(sources, TB_SYMBOL_SOURCE_UNSUPPORTED, TB_SYMBOL_SOURCE_ABBREVIATION);
    } else if (outcome != TB_SYMBOL_PENDING) {
        sources->failure.abbreviation = failure;
        fail(sources, outcome, TB_SYMBOL_SOURCE_ABBREVIATION);
    }

    return outcome != TB_SYMBOL_PENDING || before != tb_symbol_abbrev_progress(table->owner);
}


static void new_dies(TbSymbolDwarfSources_t *sources)
{
    const TbSymbolUnitEntry_t *header = &sources->headers[sources->scope].entries[sources->within];
    if (header->header.header_bytes >= header->extent.total_bytes) {
        fail(sources, TB_SYMBOL_MALFORMED, TB_SYMBOL_SOURCE_DIES);
        return;
    }

    SourceUnit_t *unit = active_unit(sources);
    unit->owner = tb_symbol_dies_create(sources->request.directory, sources->headers[sources->scope],
        (TbSymbolDieSelection_t) {
            .unit_index = sources->within,
            .descriptor = sources->request.descriptor
        }, sources->abbreviations[unit->abbreviation].owner, sources->cache);
    if (!unit->owner) {
        fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        return;
    }
    sources->phase = SOURCES_DIES;
}


static bool dies_step(TbSymbolDwarfSources_t *sources, size_t max_bytes)
{
    SourceUnit_t *unit = active_unit(sources);
    uint64_t before = tb_symbol_dies_progress(unit->owner);
    TbSymbolOutcome_e outcome = tb_symbol_dies_step(unit->owner, max_bytes);
    TbSymbolDiesFailure_t failure = tb_symbol_dies_failure(unit->owner);
    if (outcome == TB_SYMBOL_SUCCESS) {
        TbSymbolDiesView_t view;
        (void)tb_symbol_dies_view(unit->owner, &view);
        if (view.count > sources->request.limits.dies - sources->coverage.dies ||
            view.attribute_count > sources->request.limits.attributes - sources->coverage.attributes) {
            fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        } else {
            sources->coverage.dies       += (size_t)view.count;
            sources->coverage.attributes += (size_t)view.attribute_count;
            ++sources->coverage.available_units;
            ++sources->within;
            sources->phase = SOURCES_NEW_UNIT;
        }
    } else if (outcome == TB_SYMBOL_UNSUPPORTED &&
               (failure.reason == TB_SYMBOL_DIES_ROOT || failure.reason == TB_SYMBOL_DIES_CODE ||
                failure.reason == TB_SYMBOL_DIES_FORM)) {
        unavailable_unit(sources, TB_SYMBOL_SOURCE_UNSUPPORTED, TB_SYMBOL_SOURCE_DIES);
    } else if (outcome != TB_SYMBOL_PENDING) {
        sources->failure.dies = failure;
        fail(sources, outcome, TB_SYMBOL_SOURCE_DIES);
    }

    return outcome != TB_SYMBOL_PENDING || before != tb_symbol_dies_progress(unit->owner);
}


TbSymbolOutcome_e tb_symbol_dwarf_sources_step(TbSymbolDwarfSources_t *sources, size_t max_bytes)
{
    if (!sources || max_bytes < 64 || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_MALFORMED;
    if (sources->retiring)
        return TB_SYMBOL_CANCELLED;
    if (sources->outcome != TB_SYMBOL_PENDING)
        return sources->outcome;

    bool progressed = true;
    switch (sources->phase) {
        case SOURCES_ALLOCATE_SCOPES: allocate_scopes(sources); break;
        case SOURCES_SELECTIONS:      selection(sources); break;
        case SOURCES_NEW_HEADERS:     new_headers(sources); break;
        case SOURCES_HEADERS:         progressed = headers_step(sources, max_bytes); break;
        case SOURCES_ALLOCATE_UNITS:  allocate_units(sources); break;
        case SOURCES_NEW_UNIT:        new_unit(sources); break;
        case SOURCES_FIND_ABBREV:     find_abbrev(sources); break;
        case SOURCES_ABBREV:          progressed = abbreviation_step(sources, max_bytes); break;
        case SOURCES_NEW_DIES:        new_dies(sources); break;
        case SOURCES_DIES:            progressed = dies_step(sources, max_bytes); break;
    }

    if (progressed) {
        if (sources->progress == UINT64_MAX)
            fail(sources, TB_SYMBOL_RESOURCE_FAILURE, TB_SYMBOL_SOURCE_RESOURCE);
        else
            ++sources->progress;
    }

    return sources->outcome;
}


bool tb_symbol_dwarf_sources_ready(const TbSymbolDwarfSources_t *sources)
{
    return sources && !sources->retiring && sources->outcome == TB_SYMBOL_SUCCESS;
}


bool tb_symbol_dwarf_sources_capture(const TbSymbolDwarfSources_t *sources,
    TbSymbolArtifactCapture_t *capture)
{
    if (!tb_symbol_dwarf_sources_ready(sources) || !capture)
        return false;

    *capture = sources->request.capture;

    return true;
}


bool tb_symbol_dwarf_sources_coverage(const TbSymbolDwarfSources_t *sources,
    TbSymbolDwarfSourceCoverage_t *coverage)
{
    if (!tb_symbol_dwarf_sources_ready(sources) || !coverage)
        return false;

    *coverage = sources->coverage;

    return true;
}


bool tb_symbol_dwarf_sources_scope(const TbSymbolDwarfSources_t *sources, size_t index,
    TbSymbolDwarfSourceScope_t *scope)
{
    if (!tb_symbol_dwarf_sources_ready(sources) || !scope || index >= sources->request.count)
        return false;

    const SourceScope_t *slot = &sources->scopes[index];
    *scope = (TbSymbolDwarfSourceScope_t) {
        .selection    = slot->selection,
        .availability = slot->availability,
        .units        = sources->headers[index],
        .first_unit   = slot->first_unit,
        .unit_count   = slot->unit_count,
        .failure      = tb_symbol_units_failure(slot->owner)
    };

    return true;
}


bool tb_symbol_dwarf_sources_unit(const TbSymbolDwarfSources_t *sources, size_t index,
    TbSymbolDwarfSourceView_t *unit)
{
    if (!tb_symbol_dwarf_sources_ready(sources) || !unit || index >= sources->coverage.units)
        return false;

    const SourceUnit_t *slot = &sources->units[index];
    *unit = (TbSymbolDwarfSourceView_t) {
        .availability = slot->availability,
        .reason       = slot->reason,
        .scope_index  = slot->scope_index,
        .unit_index   = slot->unit_index,
        .units        = sources->headers[slot->scope_index]
    };
    if (slot->availability == TB_SYMBOL_SOURCE_AVAILABLE) {
        (void)tb_symbol_dies_view(slot->owner, &unit->tree);
        unit->abbrev = sources->abbreviations[slot->abbreviation].owner;
    }
    if (slot->reason == TB_SYMBOL_SOURCE_ABBREVIATION) {
        const TbSymbolAbbrev_t *abbrev = sources->abbreviations[slot->abbreviation].owner;
        unit->abbreviation_failure = tb_symbol_abbrev_failure(abbrev);
    } else if (slot->reason == TB_SYMBOL_SOURCE_DIES) {
        unit->die_failure = tb_symbol_dies_failure(slot->owner);
    }

    return true;
}


TbSymbolDwarfSourceFailure_t tb_symbol_dwarf_sources_failure(const TbSymbolDwarfSources_t *sources)
{
    return sources ? sources->failure : (TbSymbolDwarfSourceFailure_t) {0};
}


bool tb_symbol_dwarf_sources_cancel(TbSymbolDwarfSources_t *sources)
{
    if (!sources || sources->retiring || sources->outcome != TB_SYMBOL_PENDING)
        return false;

    sources->outcome = TB_SYMBOL_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_sources_progress(const TbSymbolDwarfSources_t *sources)
{
    return sources ? sources->progress : 0;
}


bool tb_symbol_dwarf_sources_discard(TbSymbolDwarfSources_t *sources)
{
    if (!sources)
        return true;

    sources->retiring = true;
    if (sources->units && sources->retiring_unit < sources->coverage.units) {
        tb_symbol_dies_destroy(sources->units[sources->retiring_unit++].owner);
        return false;
    }
    if (sources->abbreviations && sources->retiring_abbreviation < sources->coverage.abbreviations) {
        tb_symbol_abbrev_destroy(sources->abbreviations[sources->retiring_abbreviation++].owner);
        return false;
    }
    if (sources->scopes && sources->retiring_scope < sources->request.count) {
        tb_symbol_units_destroy(sources->scopes[sources->retiring_scope++].owner);
        return false;
    }

    TbSymbolBudget_t *cache = sources->cache;
    size_t bytes = sizeof(*sources) + sources->scope_allocation + sources->unit_allocation;
    free(sources->units);
    free(sources->abbreviations);
    free(sources->headers);
    free(sources->scopes);
    free(sources);
    (void)tb_symbol_budget_release(cache, bytes);

    return true;
}


TbSymbolReferenceStatus_e tb_symbol_dwarf_source_record_init(TbSymbolDwarfSourceLookup_t *lookup,
    const TbSymbolDwarfSources_t *sources, TbSymbolReferenceTarget_t record)
{
    if (!lookup || !tb_symbol_dwarf_sources_ready(sources) || !record.section_index ||
        record.unit_offset > record.record_offset ||
        !same_backing(record.backing, sources->request.capture.backing)) {
        return TB_SYMBOL_REFERENCE_INVALID;
    }

    *lookup = (TbSymbolDwarfSourceLookup_t) {
        .sources     = sources,
        .key         = record,
        .status      = TB_SYMBOL_REFERENCE_PENDING,
        .initialized = true
    };

    return lookup->status;
}


TbSymbolReferenceStatus_e tb_symbol_dwarf_source_type_init(TbSymbolDwarfSourceLookup_t *lookup,
    const TbSymbolDwarfSources_t *sources, TbSymbolReference_t reference)
{
    if (!lookup || !tb_symbol_dwarf_sources_ready(sources) ||
        reference.kind != TB_SYMBOL_REFERENCE_SIGNATURE ||
        !same_backing(reference.backing, sources->request.capture.backing)) {
        return TB_SYMBOL_REFERENCE_INVALID;
    }

    *lookup = (TbSymbolDwarfSourceLookup_t) {
        .sources     = sources,
        .phase       = LOOKUP_TYPE,
        .status      = TB_SYMBOL_REFERENCE_PENDING,
        .initialized = true
    };
    (void)tb_symbol_type_reference_init(&lookup->type, reference, sources->headers, sources->request.count);

    return lookup->status;
}


static void lookup_scope(TbSymbolDwarfSourceLookup_t *lookup)
{
    const TbSymbolDwarfSources_t *sources = lookup->sources;
    if (lookup->scope_index == sources->request.count) {
        lookup->status = TB_SYMBOL_REFERENCE_DEPENDENCY;
        return;
    }

    const SourceScope_t *scope = &sources->scopes[lookup->scope_index];
    if (scope->selection.section_index != lookup->key.section_index) {
        ++lookup->scope_index;
    } else if (scope->availability != TB_SYMBOL_SOURCE_AVAILABLE) {
        lookup->status = TB_SYMBOL_REFERENCE_COVERAGE;
    } else {
        lookup->phase = LOOKUP_UNIT;
    }
}


static void lookup_unit(TbSymbolDwarfSourceLookup_t *lookup)
{
    const SourceScope_t *scope = &lookup->sources->scopes[lookup->scope_index];
    if (lookup->unit_index == scope->unit_count) {
        lookup->status = TB_SYMBOL_REFERENCE_RANGE;
        return;
    }
    const TbSymbolUnitsView_t *headers = &lookup->sources->headers[lookup->scope_index];
    if (headers->entries[lookup->unit_index].offset != lookup->key.unit_offset) {
        ++lookup->unit_index;
        return;
    }

    (void)tb_symbol_dwarf_sources_unit(lookup->sources, scope->first_unit + lookup->unit_index,
        &lookup->source);
    if (lookup->source.availability == TB_SYMBOL_SOURCE_UNSUPPORTED) {
        lookup->status = TB_SYMBOL_REFERENCE_UNSUPPORTED;
    } else if (lookup->source.availability == TB_SYMBOL_SOURCE_DEPENDENCY) {
        lookup->status = TB_SYMBOL_REFERENCE_DEPENDENCY;
    } else {
        lookup->need = (TbSymbolReferenceNeed_t) {
            .backing       = lookup->key.backing,
            .section_index = lookup->key.section_index,
            .unit_index    = lookup->unit_index,
            .unit_offset   = lookup->key.unit_offset,
            .record_offset = lookup->key.record_offset
        };
        lookup->phase = LOOKUP_DIE;
    }
}


static void lookup_type(TbSymbolDwarfSourceLookup_t *lookup)
{
    TbSymbolReferenceStatus_e status = tb_symbol_type_reference_step(&lookup->type);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    if ((status == TB_SYMBOL_REFERENCE_READY || status == TB_SYMBOL_REFERENCE_MISSING_TYPE) &&
        lookup->sources->coverage.unsupported_scopes) {
        lookup->status = TB_SYMBOL_REFERENCE_COVERAGE;
        return;
    }
    if (status != TB_SYMBOL_REFERENCE_READY) {
        lookup->status = status;
        return;
    }

    (void)tb_symbol_type_reference_need(&lookup->type, &lookup->need);
    lookup->key = (TbSymbolReferenceTarget_t) {
        .backing       = lookup->need.backing,
        .section_index = lookup->need.section_index,
        .unit_offset   = lookup->need.unit_offset,
        .record_offset = lookup->need.record_offset
    };
    lookup->phase = LOOKUP_SCOPE;
}


TbSymbolReferenceStatus_e tb_symbol_dwarf_source_lookup_step(TbSymbolDwarfSourceLookup_t *lookup,
    unsigned max_steps)
{
    if (!lookup || !lookup->initialized || !max_steps || max_steps > 256)
        return TB_SYMBOL_REFERENCE_INVALID;
    if (!tb_symbol_dwarf_sources_ready(lookup->sources)) {
        lookup->status = TB_SYMBOL_REFERENCE_DEPENDENCY;
        return lookup->status;
    }

    for (unsigned i = 0; i < max_steps && lookup->status == TB_SYMBOL_REFERENCE_PENDING; ++i) {
        switch (lookup->phase) {
            case LOOKUP_SCOPE: lookup_scope(lookup); break;
            case LOOKUP_UNIT: lookup_unit(lookup); break;
            case LOOKUP_DIE:
                lookup->status = tb_symbol_reference_target(lookup->need, lookup->source.tree,
                    &lookup->target);
                break;
            case LOOKUP_TYPE: lookup_type(lookup); break;
            default: lookup->status = TB_SYMBOL_REFERENCE_INVALID; break;
        }
        if (lookup->progress == UINT64_MAX)
            lookup->status = TB_SYMBOL_REFERENCE_INVALID;
        else
            ++lookup->progress;
    }

    return lookup->status;
}


bool tb_symbol_dwarf_source_lookup_view(const TbSymbolDwarfSourceLookup_t *lookup,
    TbSymbolDwarfSourceView_t *source, TbSymbolReferenceTarget_t *target)
{
    if (!lookup || !lookup->initialized || lookup->status != TB_SYMBOL_REFERENCE_FOUND ||
        !source || !target ||
        !tb_symbol_dwarf_sources_ready(lookup->sources)) {
        return false;
    }

    *source = lookup->source;
    *target = lookup->target;

    return true;
}
