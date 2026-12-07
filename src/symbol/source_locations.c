#include "symbol/source_locations.h"
#include "symbol/dwarf_provenance.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    SOURCE_SEMANTICS,
    SOURCE_PROVENANCE,
    SOURCE_CANDIDATE,
    SOURCE_PATH,
    SOURCE_RELOCATIONS,
    SOURCE_FIND_LINE,
    SOURCE_ROWS,
    SOURCE_ROW_FILE,
    SOURCE_SECTION,
    SOURCE_DONE
} SourceLocationsPhase_e;

struct tb_symbol_source_locations {
    TbSymbolSourceLocationsRequest_t   request;
    TbSymbolBudget_t                  *account;
    TbSymbolDwarfSemantics_t           *semantics;
    TbSymbolDwarfProvenance_t          *provenance;
    TbSymbolDwarfProvenanceView_t       provenance_view;
    TbSymbolDwarfProvenanceCandidate_t  candidate;
    TbSymbolDwarfLineView_t             program;
    TbSymbolSourceFile_t                row_file;
    TbSymbolCompiledLocation_t         *rows;
    TbSymbolSourceLocationsView_t       view;
    TbSymbolFileFailure_t               failure;
    TbSymbolOutcome_e                   outcome;
    SourceLocationsPhase_e              phase;
    size_t                             charge;
    size_t                             candidate_cursor;
    size_t                             selected_candidate;
    size_t                             path_cursor;
    size_t                             path_bytes;
    size_t                             row;
    uint64_t                           section;
    uint64_t                           selected_section;
    uint64_t                           progress;
    uint64_t                           child_progress;
    bool                               found;
};

static void finish(TbSymbolSourceLocations_t *locations, TbSymbolOutcome_e outcome)
{
    locations->outcome = outcome;
    locations->phase = SOURCE_DONE;
}


TbSymbolSourceLocations_t *tb_symbol_source_locations_create(TbSymbolSourceLocationsRequest_t request,
    TbSymbolBudget_t *construction)
{
    const TbSymbolPreparedLocation_t *source = &request.source;
    if (!construction || !request.directory.header || !request.directory.entries ||
        !request.directory.count || !request.sources ||
        request.descriptor < 0 || !request.capacity ||
        request.capacity > SIZE_MAX / sizeof(TbSymbolCompiledLocation_t) ||
        !request.line || request.line > INT32_MAX || !source->path ||
        source->kind != TB_SYMBOL_PREPARE_RECORDED_SOURCE ||
        !tb_symbol_record_valid(&source->record) || source->record.kind != TB_SYMBOL_RECORD_DIE ||
        !tb_symbol_record_valid(&source->source_record) ||
        source->source_record.kind != TB_SYMBOL_RECORD_DIE ||
        source->record.content_id != request.recipe.capture.content ||
        source->source_record.content_id != source->record.content_id || source->source_derivation > 1 ||
        source->record.section_index >= request.directory.count ||
        source->source_record.section_index >= request.directory.count ||
        request.directory.backing.key.device != request.recipe.capture.backing.key.device ||
        request.directory.backing.key.inode != request.recipe.capture.backing.key.inode ||
        request.directory.backing.bytes != request.recipe.capture.backing.bytes ||
        !tb_symbol_budget_reserve(construction, sizeof(TbSymbolSourceLocations_t)))
        return NULL;

    TbSymbolSourceLocations_t *locations = calloc(1, sizeof(*locations));
    if (!locations) {
        (void)tb_symbol_budget_release(construction, sizeof(*locations));
        return NULL;
    }
    locations->account = construction;
    locations->request = request;
    locations->path_bytes = strnlen(source->path, 4096);
    locations->view.capture = request.recipe.capture;
    locations->view.source = request.source;
    locations->view.requested_line = request.line;
    locations->view.record_section_bytes =
        request.directory.entries[source->record.section_index].header.bytes;
    locations->view.source_section_bytes =
        request.directory.entries[source->source_record.section_index].header.bytes;
    locations->selected_section = UINT64_MAX;
    if (!locations->path_bytes || locations->path_bytes == 4096 ||
        (request.directory.header->object_type != ET_EXEC &&
         request.directory.header->object_type != ET_DYN)) {
        finish(locations, TB_SYMBOL_UNSUPPORTED);
        return locations;
    }

    locations->charge = request.capacity * sizeof(TbSymbolCompiledLocation_t);
    if (!tb_symbol_budget_reserve(construction, locations->charge)) {
        locations->charge = 0;
        finish(locations, TB_SYMBOL_RESOURCE_FAILURE);
        return locations;
    }
    locations->rows = calloc(request.capacity, sizeof(*locations->rows));
    if (!locations->rows) {
        finish(locations, TB_SYMBOL_RESOURCE_FAILURE);
        return locations;
    }
    locations->semantics = tb_symbol_dwarf_semantics_create((TbSymbolDwarfSemanticsRequest_t) {
        .sources = request.sources,
        .selected = {
            .backing       = request.recipe.capture.backing,
            .section_index = source->record.section_index,
            .unit_offset   = source->record.unit_offset,
            .record_offset = source->record.record_offset,
            .entry_index   = UINT64_MAX
        },
        .associations      = request.recipe.associations,
        .association_count = request.recipe.association_count,
        .limits            = request.recipe.semantics
    }, construction);
    if (!locations->semantics)
        finish(locations, TB_SYMBOL_RESOURCE_FAILURE);
    return locations;
}


static void semantics_step(TbSymbolSourceLocations_t *locations, size_t maximum)
{
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(locations->semantics,
        maximum < 256 ? maximum : 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status != TB_SYMBOL_SEMANTIC_READY) {
        finish(locations, status == TB_SYMBOL_SEMANTIC_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_SEMANTIC_DEPENDENCY || status == TB_SYMBOL_SEMANTIC_UNSUPPORTED ||
              status == TB_SYMBOL_SEMANTIC_CONFLICT ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED);
        return;
    }

    TbSymbolDiscoveryBuild_t recipe = locations->request.recipe;
    locations->provenance = tb_symbol_dwarf_provenance_create((TbSymbolDwarfProvenanceRequest_t) {
        .metadata = {
            .sources             = locations->request.sources,
            .semantics           = locations->semantics,
            .directory           = locations->request.directory,
            .string_section      = recipe.string_section,
            .line_string_section = recipe.line_string_section,
            .offset_section      = recipe.offset_section,
            .descriptor          = locations->request.descriptor,
            .text_bytes          = recipe.text_bytes
        },
        .line_section = recipe.line_section,
        .line_entries = recipe.line_entries,
        .line_fields  = recipe.line_fields,
        .line_rows    = recipe.line_rows,
        .line_files   = recipe.line_files,
        .path_bytes   = recipe.path_bytes,
        .image_directory = {
            .data  = recipe.image_directory.data,
            .bytes = recipe.image_directory.bytes
        }
    }, locations->account);
    if (!locations->provenance)
        finish(locations, TB_SYMBOL_RESOURCE_FAILURE);
    else
        locations->phase = SOURCE_PROVENANCE;
}


static void provenance_step(TbSymbolSourceLocations_t *locations, size_t maximum)
{
    TbSymbolDwarfProvenanceStatus_e status = tb_symbol_dwarf_provenance_step(locations->provenance, maximum);
    if (status == TB_SYMBOL_PROVENANCE_PENDING)
        return;
    if ((status != TB_SYMBOL_PROVENANCE_READY && status != TB_SYMBOL_PROVENANCE_PARTIAL) ||
        !tb_symbol_dwarf_provenance_view(locations->provenance, &locations->provenance_view)) {
        TbSymbolDwarfProvenanceFailure_t failure = tb_symbol_dwarf_provenance_failure(locations->provenance);
        locations->failure = failure.read.reason ? failure.read : failure.line.read;
        finish(locations, status == TB_SYMBOL_PROVENANCE_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_PROVENANCE_OPERATIONAL ? TB_SYMBOL_OPERATIONAL_FAILURE
            : status == TB_SYMBOL_PROVENANCE_MALFORMED || status == TB_SYMBOL_PROVENANCE_INVALID
                ? TB_SYMBOL_MALFORMED : TB_SYMBOL_UNSUPPORTED);
        return;
    }
    locations->phase = SOURCE_CANDIDATE;
}


static void candidate_step(TbSymbolSourceLocations_t *locations)
{
    if (locations->candidate_cursor == locations->provenance_view.candidates) {
        if (!locations->found) {
            finish(locations, TB_SYMBOL_UNSUPPORTED);
            return;
        }
        if (!tb_symbol_dwarf_provenance_candidate(locations->provenance, locations->selected_candidate,
                &locations->candidate) ||
            !tb_symbol_dwarf_provenance_program(locations->provenance, locations->selected_candidate,
                &locations->program)) {
            finish(locations, TB_SYMBOL_UNSUPPORTED);
            return;
        }
        locations->view.line_section = locations->candidate.file.line_section;
        if (locations->view.line_section >= locations->request.directory.count) {
            finish(locations, TB_SYMBOL_MALFORMED);
            return;
        }
        locations->view.line_section_bytes =
            locations->request.directory.entries[locations->view.line_section].header.bytes;
        locations->view.line_offset = locations->program.program.header.table_offset;
        locations->view.line_bytes = locations->program.program.header.extent.total_bytes;
        locations->section = 0;
        locations->phase = SOURCE_RELOCATIONS;
        return;
    }

    TbSymbolDwarfProvenanceCandidate_t candidate;
    if (!tb_symbol_dwarf_provenance_candidate(locations->provenance, locations->candidate_cursor,
            &candidate)) {
        finish(locations, TB_SYMBOL_MALFORMED);
        return;
    }
    TbSymbolRecordId_t owner = locations->request.source.source_record;
    uint64_t choice = locations->request.source.source_derivation;
    if (candidate.owner.section_index != owner.section_index ||
        candidate.owner.unit_offset != owner.unit_offset ||
        candidate.owner.record_offset != owner.record_offset) {
        ++locations->candidate_cursor;
        return;
    }
    if (!candidate.context_available || !candidate.file_available || candidate.partial ||
        choice >= candidate.context.count ||
        candidate.context.candidates[choice].status != TB_SYMBOL_SOURCE_PATH_COMPLETE ||
        candidate.context.candidates[choice].path.recorded_bytes != locations->path_bytes) {
        finish(locations, TB_SYMBOL_UNSUPPORTED);
        return;
    }
    locations->candidate = candidate;
    locations->path_cursor = 0;
    locations->phase = SOURCE_PATH;
}


static void path_step(TbSymbolSourceLocations_t *locations, size_t maximum)
{
    uint64_t choice = locations->request.source.source_derivation;
    const unsigned char *path = locations->candidate.context.candidates[choice].path.recorded;
    size_t bytes = locations->path_bytes - locations->path_cursor;
    if (bytes > maximum)
        bytes = maximum;
    if (memcmp(path + locations->path_cursor,
            locations->request.source.path + locations->path_cursor, bytes) != 0) {
        finish(locations, TB_SYMBOL_UNSUPPORTED);
        return;
    }
    locations->path_cursor += bytes;
    if (locations->path_cursor != locations->path_bytes)
        return;
    if (locations->found) {
        finish(locations, TB_SYMBOL_MALFORMED);
        return;
    }
    locations->found = true;
    locations->selected_candidate = locations->candidate_cursor++;
    locations->phase = SOURCE_CANDIDATE;
}


static void relocation_step(TbSymbolSourceLocations_t *locations)
{
    if (locations->section == locations->request.directory.count) {
        locations->row = 0;
        locations->phase = SOURCE_FIND_LINE;
        return;
    }
    TbSymbolElfSection_t section = locations->request.directory.entries[locations->section++].header;
    if ((section.type == SHT_REL || section.type == SHT_RELA) &&
        section.info == locations->view.line_section)
        finish(locations, TB_SYMBOL_UNSUPPORTED);
}


static void line_step(TbSymbolSourceLocations_t *locations)
{
    TbSymbolLineView_t program = locations->program.program;
    if (locations->row == program.row_count) {
        if (!locations->view.line || locations->view.line > INT32_MAX) {
            finish(locations, TB_SYMBOL_UNSUPPORTED);
            return;
        }
        locations->row = 0;
        locations->phase = SOURCE_ROWS;
        return;
    }
    TbSymbolLineRow_t row = program.rows[locations->row++];
    if (!row.end_sequence && row.file == locations->candidate.file.file_index &&
        row.line >= locations->request.line && (!locations->view.line || row.line < locations->view.line))
        locations->view.line = row.line;
}


static void rows_step(TbSymbolSourceLocations_t *locations)
{
    TbSymbolLineView_t program = locations->program.program;
    if (locations->row == program.row_count) {
        locations->view.locations = locations->rows;
        finish(locations, locations->view.count ? TB_SYMBOL_SUCCESS : TB_SYMBOL_UNSUPPORTED);
        return;
    }
    TbSymbolLineRow_t row = program.rows[locations->row];
    if (row.end_sequence || row.file != locations->candidate.file.file_index ||
        row.line != locations->view.line) {
        ++locations->row;
        return;
    }
    if (row.operation || row.isa || locations->view.count == locations->request.capacity) {
        finish(locations, row.operation || row.isa ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_RESOURCE_FAILURE);
        return;
    }
    TbSymbolSourceFileStatus_e status = tb_symbol_source_file_init(&locations->row_file,
        locations->request.directory, locations->program.reference, locations->program.files,
        locations->program.program, (TbSymbolSourceSections_t) {
            .line         = locations->request.recipe.line_section,
            .strings      = locations->request.recipe.string_section,
            .line_strings = locations->request.recipe.line_string_section
        }, (TbSymbolSourceFileSelection_t) {
            .kind  = TB_SYMBOL_SOURCE_FILE_ROW,
            .index = locations->row
        });
    if (status != TB_SYMBOL_SOURCE_FILE_PENDING)
        finish(locations, TB_SYMBOL_UNSUPPORTED);
    else
        locations->phase = SOURCE_ROW_FILE;
}


static void row_file_step(TbSymbolSourceLocations_t *locations)
{
    TbSymbolSourceFileStatus_e status = tb_symbol_source_file_step(&locations->row_file, 256);
    if (status == TB_SYMBOL_SOURCE_FILE_PENDING)
        return;
    TbSymbolSourceFileView_t file;
    if (status != TB_SYMBOL_SOURCE_FILE_FOUND || !tb_symbol_source_file_view(&locations->row_file, &file) ||
        file.file_offset != locations->candidate.file.file_offset ||
        file.line_section != locations->candidate.file.line_section) {
        finish(locations, status == TB_SYMBOL_SOURCE_FILE_MALFORMED
            ? TB_SYMBOL_MALFORMED : TB_SYMBOL_UNSUPPORTED);
        return;
    }
    locations->selected_section = UINT64_MAX;
    locations->section = 1;
    locations->phase = SOURCE_SECTION;
}


static void section_step(TbSymbolSourceLocations_t *locations)
{
    TbSymbolLineRow_t row = locations->program.program.rows[locations->row];
    if (locations->section == locations->request.directory.count) {
        if (locations->selected_section == UINT64_MAX) {
            finish(locations, TB_SYMBOL_UNSUPPORTED);
            return;
        }
        locations->rows[locations->view.count++] = (TbSymbolCompiledLocation_t) {
            .row       = locations->row,
            .section   = locations->selected_section,
            .address   = row.address,
            .operation = row.operation
        };
        ++locations->row;
        locations->phase = SOURCE_ROWS;
        return;
    }

    uint64_t ordinal = locations->section++;
    TbSymbolElfSection_t section = locations->request.directory.entries[ordinal].header;
    if (section.type != SHT_PROGBITS || !(section.flags & (uint64_t)SHF_ALLOC) ||
        !(section.flags & (uint64_t)SHF_EXECINSTR) ||
        (section.flags & ((uint64_t)SHF_TLS | (uint64_t)SHF_COMPRESSED)) ||
        row.address < section.address || row.address - section.address >= section.bytes)
        return;
    if (locations->selected_section != UINT64_MAX)
        finish(locations, TB_SYMBOL_UNSUPPORTED);
    else
        locations->selected_section = ordinal;
}


TbSymbolOutcome_e tb_symbol_source_locations_step(TbSymbolSourceLocations_t *locations, size_t max_bytes)
{
    if (!locations)
        return TB_SYMBOL_MALFORMED;
    if (locations->outcome != TB_SYMBOL_PENDING)
        return locations->outcome;
    if (max_bytes < 64 || max_bytes > 65536) {
        finish(locations, TB_SYMBOL_MALFORMED);
        return locations->outcome;
    }

    SourceLocationsPhase_e before = locations->phase;
    uint64_t progress = locations->child_progress;
    switch (locations->phase) {
    case SOURCE_SEMANTICS:
        semantics_step(locations, max_bytes);
        break;
    case SOURCE_PROVENANCE:
        provenance_step(locations, max_bytes);
        break;
    case SOURCE_CANDIDATE:
        candidate_step(locations);
        break;
    case SOURCE_PATH:
        path_step(locations, max_bytes);
        break;
    case SOURCE_RELOCATIONS:
        relocation_step(locations);
        break;
    case SOURCE_FIND_LINE:
        line_step(locations);
        break;
    case SOURCE_ROWS:
        rows_step(locations);
        break;
    case SOURCE_ROW_FILE:
        row_file_step(locations);
        break;
    case SOURCE_SECTION:
        section_step(locations);
        break;
    case SOURCE_DONE:
        break;
    }
    locations->child_progress = locations->phase == SOURCE_SEMANTICS
        ? tb_symbol_dwarf_semantics_progress(locations->semantics)
        : locations->phase == SOURCE_PROVENANCE
            ? tb_symbol_dwarf_provenance_progress(locations->provenance) : 0;
    if (before != locations->phase || progress != locations->child_progress ||
        (before != SOURCE_SEMANTICS && before != SOURCE_PROVENANCE && before != SOURCE_DONE))
        ++locations->progress;
    return locations->outcome;
}


bool tb_symbol_source_locations_view(const TbSymbolSourceLocations_t *locations,
    TbSymbolSourceLocationsView_t *view)
{
    if (!locations || !view || locations->outcome != TB_SYMBOL_SUCCESS)
        return false;
    *view = locations->view;
    return true;
}


TbSymbolFileFailure_t tb_symbol_source_locations_failure(const TbSymbolSourceLocations_t *locations)
{
    return locations ? locations->failure : (TbSymbolFileFailure_t) {0};
}


uint64_t tb_symbol_source_locations_progress(const TbSymbolSourceLocations_t *locations)
{
    return locations ? locations->progress : 0;
}


bool tb_symbol_source_locations_discard(TbSymbolSourceLocations_t *locations)
{
    if (!locations)
        return true;
    if (!tb_symbol_dwarf_provenance_discard(locations->provenance))
        return false;
    locations->provenance = NULL;
    if (!tb_symbol_dwarf_semantics_discard(locations->semantics))
        return false;
    locations->semantics = NULL;
    TbSymbolBudget_t *account = locations->account;
    free(locations->rows);
    if (locations->charge)
        (void)tb_symbol_budget_release(account, locations->charge);
    free(locations);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolSourceLocations_t));
    return true;
}
