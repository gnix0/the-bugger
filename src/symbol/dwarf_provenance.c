#include "symbol/dwarf_provenance.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    TbSymbolDwarfProvenanceCandidate_t  view;
    TbSymbolDwarfSourceView_t           source;
    TbSymbolLineReference_t             reference;
    TbSymbolDwarfLine_t                *line;
    TbSymbolDwarfLineView_t             table;
    TbSymbolSourceFile_t                file;
    TbSymbolText_t                     *directory;
    TbSymbolTextView_t                  directory_view;
    TbSymbolString_t                   *string;
    TbSymbolFile_t                     *reader;
    TbSymbolStringView_t                strings[4];
    unsigned char                      *texts[4];
    size_t                              lengths[4];
    bool                                available[4];
    TbSymbolSourcePath_t                paths[2];
    TbSymbolSourceCandidate_t           choices[2];
    TbSymbolSourceContext_t             context;
    unsigned char                      *buffers[4];
    size_t                              allocation;
    size_t                              text_bytes;
    size_t                              scan;
    unsigned                            matches[3];
    bool                                unresolved[3];
    unsigned                            text;
    unsigned                            path;
    size_t                              copied;
    bool                                directory_available;
} ProvenanceCandidate_t;

typedef struct {
    ProvenanceCandidate_t *owner;
} ProvenanceSlot_t;

typedef enum {
    PROVENANCE_ALLOCATE,
    PROVENANCE_BEGIN_FIELD,
    PROVENANCE_OWNERS,
    PROVENANCE_OWNER_LOOKUP,
    PROVENANCE_FIND_OWNER,
    PROVENANCE_VALUE_LOOKUP,
    PROVENANCE_CONSTANT,
    PROVENANCE_NEXT_CANDIDATE,
    PROVENANCE_CANDIDATE_LOOKUP,
    PROVENANCE_COORDINATES,
    PROVENANCE_LINE_REFERENCE,
    PROVENANCE_LINE,
    PROVENANCE_FILE,
    PROVENANCE_DIRECTORY,
    PROVENANCE_BEGIN_STRING,
    PROVENANCE_STRING,
    PROVENANCE_TEXT_ALLOCATE,
    PROVENANCE_TEXT_REQUEST,
    PROVENANCE_TEXT_READ,
    PROVENANCE_TEXT_COPY,
    PROVENANCE_BEGIN_PATH,
    PROVENANCE_PATH,
    PROVENANCE_CONTEXT
} ProvenancePhase_e;

struct tb_symbol_dwarf_provenance {
    TbSymbolDwarfProvenanceRequest_t  request;
    TbSymbolBudget_t                 *construction;
    TbSymbolDwarfSemanticView_t       semantic;
    TbSymbolGraphView_t               graph;
    TbSymbolInherit_t                 owners;
    TbSymbolInheritSlot_t            *slots;
    TbSymbolDwarfCoordinateFact_t    *facts;
    ProvenanceSlot_t                 *candidates;
    ProvenanceCandidate_t            *candidate;
    TbSymbolDwarfSourceLookup_t       lookup;
    TbSymbolDwarfSourceView_t         source;
    TbSymbolReferenceTarget_t         target;
    TbSymbolConstant_t                constant;
    TbSymbolFileView_t                input;
    size_t                            input_copied;
    TbSymbolDwarfProvenanceFailure_t  failure;
    size_t                            allocation;
    size_t                            node;
    size_t                            next;
    size_t                            count;
    size_t                            retire;
    unsigned                          field;
    uint64_t                          progress;
    ProvenancePhase_e                 phase;
    TbSymbolDwarfProvenanceStatus_e   status;
    bool                              partial;
    bool                              retiring;
};

static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.revision == b.revision && a.content == b.content &&
        a.content_revision == b.content_revision && a.slot == b.slot && a.backing.bytes == b.backing.bytes &&
        a.backing.key.device == b.backing.key.device && a.backing.key.inode == b.backing.key.inode;
}


static bool dependencies(const TbSymbolDwarfProvenance_t *provenance)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;

    return tb_symbol_dwarf_sources_capture(provenance->request.metadata.sources, &capture) &&
        tb_symbol_dwarf_semantics_view(provenance->request.metadata.semantics, &semantic) &&
        same_capture(capture, provenance->semantic.capture) && same_capture(capture, semantic.capture);
}


static void fail(TbSymbolDwarfProvenance_t *provenance, TbSymbolDwarfProvenanceStatus_e status,
    TbSymbolDwarfProvenanceStage_e stage)
{
    provenance->status        = status;
    provenance->failure.stage = stage;
    provenance->failure.node  = provenance->node;
    provenance->failure.field = provenance->field;
}


static void *allocate(TbSymbolDwarfProvenance_t *provenance, size_t count, size_t stride, size_t *charge)
{
    if (!count || !stride || count > (SIZE_MAX - *charge) / stride)
        return NULL;

    size_t bytes = count * stride;
    if (!tb_symbol_budget_reserve(provenance->construction, bytes))
        return NULL;

    *charge += bytes;
    return calloc(count, stride);
}


TbSymbolDwarfProvenance_t *tb_symbol_dwarf_provenance_create(TbSymbolDwarfProvenanceRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolDwarfSemanticView_t semantic;
    TbSymbolArtifactCapture_t capture;
    TbSymbolSectionsView_t directory = request.metadata.directory;
    if (!construction || !request.path_bytes || !request.metadata.text_bytes ||
        !request.line_entries || !request.line_fields || !request.line_rows || !request.line_files ||
        request.metadata.descriptor < 0 || (request.image_directory.bytes && !request.image_directory.data) ||
        !tb_symbol_dwarf_semantics_view(request.metadata.semantics, &semantic) ||
        !tb_symbol_dwarf_sources_capture(request.metadata.sources, &capture) ||
        !same_capture(capture, semantic.capture) || !semantic.scopes.node_count ||
        !directory.header || !directory.layout || !directory.entries ||
        directory.count != directory.layout->sections.count ||
        directory.backing.bytes != capture.backing.bytes ||
        directory.backing.key.device != capture.backing.key.device ||
        directory.backing.key.inode != capture.backing.key.inode) {
        return NULL;
    }
    uint64_t roles[] = {request.line_section, request.metadata.string_section,
        request.metadata.line_string_section, request.metadata.offset_section};
    for (size_t i = 0; i < sizeof(roles) / sizeof(*roles); ++i) {
        if (roles[i] != UINT64_MAX && (!roles[i] || roles[i] >= directory.count))
            return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfProvenance_t)))
        return NULL;

    TbSymbolDwarfProvenance_t *provenance = calloc(1, sizeof(*provenance));
    if (!provenance) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfProvenance_t));
        return NULL;
    }
    provenance->request      = request;
    provenance->construction = construction;
    provenance->semantic     = semantic;
    provenance->graph        = semantic.scopes.nodes[0].relationships;

    return provenance;
}


static void allocate_fields(TbSymbolDwarfProvenance_t *provenance)
{
    size_t count = provenance->graph.count;
    if (!count || count > SIZE_MAX / 3) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }

    provenance->slots = allocate(provenance, count * 3, sizeof(*provenance->slots), &provenance->allocation);
    provenance->facts = allocate(provenance, count * 3, sizeof(*provenance->facts), &provenance->allocation);
    provenance->candidates = allocate(provenance, count, sizeof(*provenance->candidates),
        &provenance->allocation);
    if (!provenance->slots || !provenance->facts || !provenance->candidates) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    provenance->phase = PROVENANCE_BEGIN_FIELD;
}


static TbSymbolConstantField_e field_name(unsigned field)
{
    static const TbSymbolConstantField_e names[] = {
        TB_SYMBOL_CONSTANT_DECL_FILE, TB_SYMBOL_CONSTANT_DECL_LINE, TB_SYMBOL_CONSTANT_DECL_COLUMN
    };
    return field < 3 ? names[field] : TB_SYMBOL_CONSTANT_DECL_COLUMN;
}


static void begin_field(TbSymbolDwarfProvenance_t *provenance)
{
    if (provenance->field == 3) {
        provenance->next  = 0;
        provenance->phase = PROVENANCE_NEXT_CANDIDATE;
        return;
    }
    if (tb_symbol_inherit_init(&provenance->owners, provenance->graph, field_name(provenance->field),
            provenance->slots + provenance->field * provenance->graph.count, provenance->graph.count) !=
        TB_SYMBOL_INHERIT_PENDING) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_OWNERS);
        return;
    }
    provenance->next  = 0;
    provenance->phase = PROVENANCE_OWNERS;
}


static void start_lookup(TbSymbolDwarfProvenance_t *provenance, TbSymbolReferenceTarget_t record,
    ProvenancePhase_e phase)
{
    if (tb_symbol_dwarf_source_record_init(&provenance->lookup, provenance->request.metadata.sources,
            record) != TB_SYMBOL_REFERENCE_PENDING) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_LOOKUP);
        return;
    }
    provenance->phase = phase;
}


static void owners(TbSymbolDwarfProvenance_t *provenance)
{
    TbSymbolInheritStatus_e status = tb_symbol_inherit_step(&provenance->owners, 256);
    if (status == TB_SYMBOL_INHERIT_PENDING)
        return;
    if (status == TB_SYMBOL_INHERIT_SOURCE) {
        TbSymbolInheritNeed_t need;
        if (!tb_symbol_inherit_need(&provenance->owners, &need)) {
            fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_OWNERS);
            return;
        }
        start_lookup(provenance, need.record, PROVENANCE_OWNER_LOOKUP);
    } else if (status == TB_SYMBOL_INHERIT_ABSENT || status == TB_SYMBOL_INHERIT_UNIQUE ||
               status == TB_SYMBOL_INHERIT_MULTIPLE) {
        provenance->phase = PROVENANCE_FIND_OWNER;
    } else {
        (void)tb_symbol_inherit_failure(&provenance->owners, &provenance->failure.inheritance);
        fail(provenance, status == TB_SYMBOL_INHERIT_CONFLICT ? TB_SYMBOL_PROVENANCE_CONFLICT :
            status == TB_SYMBOL_INHERIT_DEPENDENCY ? TB_SYMBOL_PROVENANCE_DEPENDENCY :
            status == TB_SYMBOL_INHERIT_UNSUPPORTED ? TB_SYMBOL_PROVENANCE_UNSUPPORTED :
            TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_OWNERS);
    }
}


static void find_owner(TbSymbolDwarfProvenance_t *provenance)
{
    if (provenance->next == provenance->graph.count) {
        ++provenance->field;
        provenance->phase = PROVENANCE_BEGIN_FIELD;
        return;
    }

    provenance->node = provenance->next++;
    TbSymbolInheritOwner_t owner;
    if (!tb_symbol_inherit_owner(&provenance->owners, provenance->node, &owner))
        return;
    start_lookup(provenance, provenance->graph.nodes[provenance->node].record, PROVENANCE_VALUE_LOOKUP);
}


static void lookup(TbSymbolDwarfProvenance_t *provenance)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_lookup_step(&provenance->lookup, 256);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    provenance->failure.lookup = status;
    if (status != TB_SYMBOL_REFERENCE_FOUND || !tb_symbol_dwarf_source_lookup_view(&provenance->lookup,
            &provenance->source, &provenance->target)) {
        fail(provenance, status == TB_SYMBOL_REFERENCE_COVERAGE || status == TB_SYMBOL_REFERENCE_UNSUPPORTED ?
            TB_SYMBOL_PROVENANCE_UNSUPPORTED : status == TB_SYMBOL_REFERENCE_DEPENDENCY ?
            TB_SYMBOL_PROVENANCE_DEPENDENCY : TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_LOOKUP);
        return;
    }
    if (provenance->phase == PROVENANCE_OWNER_LOOKUP) {
        if (tb_symbol_inherit_source(&provenance->owners, &provenance->source.units,
                &provenance->source.tree, provenance->source.unit_index) != TB_SYMBOL_INHERIT_PENDING) {
            fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_OWNERS);
            return;
        }
        provenance->phase = PROVENANCE_OWNERS;
    } else if (provenance->phase == PROVENANCE_VALUE_LOOKUP) {
        if (provenance->field >= 3 || tb_symbol_constant_init(&provenance->constant, provenance->source.tree,
                provenance->target.entry_index, field_name(provenance->field)) !=
            TB_SYMBOL_CONSTANT_PENDING) {
            fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_CONSTANT);
            return;
        }
        provenance->phase = PROVENANCE_CONSTANT;
    } else {
        provenance->candidate->source = provenance->source;
        provenance->candidate->scan   = 0;
        provenance->phase            = PROVENANCE_COORDINATES;
    }
}


static void constant(TbSymbolDwarfProvenance_t *provenance)
{
    TbSymbolConstantStatus_e status = tb_symbol_constant_step(&provenance->constant, 256);
    if (status == TB_SYMBOL_CONSTANT_SCHEMA) {
        TbSymbolAbbrevView_t schema;
        if (!tb_symbol_abbrev_view(provenance->source.abbrev, &schema)) {
            fail(provenance, TB_SYMBOL_PROVENANCE_DEPENDENCY, TB_SYMBOL_PROVENANCE_CONSTANT);
            return;
        }
        if (tb_symbol_constant_schema(&provenance->constant, &schema) != TB_SYMBOL_CONSTANT_PENDING)
            fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_CONSTANT);
        return;
    }
    if (status == TB_SYMBOL_CONSTANT_PENDING)
        return;
    (void)tb_symbol_constant_selection(&provenance->constant, &provenance->failure.attribute);
    if (status != TB_SYMBOL_CONSTANT_FOUND && status != TB_SYMBOL_CONSTANT_UNSUPPORTED) {
        fail(provenance, status == TB_SYMBOL_CONSTANT_CONFLICT ? TB_SYMBOL_PROVENANCE_CONFLICT :
            status == TB_SYMBOL_CONSTANT_DEPENDENCY ? TB_SYMBOL_PROVENANCE_DEPENDENCY :
            TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_CONSTANT);
        return;
    }

    TbSymbolDwarfCoordinateFact_t *fact =
        &provenance->facts[provenance->field * provenance->graph.count + provenance->node];
    fact->node   = provenance->node;
    fact->owner  = true;
    fact->status = status;
    if (status == TB_SYMBOL_CONSTANT_FOUND)
        (void)tb_symbol_constant_view(&provenance->constant, &fact->value);
    else
        provenance->partial = true;
    provenance->phase = PROVENANCE_FIND_OWNER;
}


static void finish_candidate(TbSymbolDwarfProvenance_t *provenance, TbSymbolDwarfProvenanceStatus_e status)
{
    provenance->candidate->view.status = status;
    if (status != TB_SYMBOL_PROVENANCE_READY || provenance->candidate->view.partial ||
        provenance->candidate->view.coordinate_status != TB_SYMBOL_SOURCE_PREPARE_READY) {
        provenance->partial = true;
    }
    provenance->candidate = NULL;
    provenance->phase     = PROVENANCE_NEXT_CANDIDATE;
}


static void next_candidate(TbSymbolDwarfProvenance_t *provenance)
{
    if (provenance->next == provenance->graph.count) {
        provenance->status = provenance->partial || provenance->count > 1 ? TB_SYMBOL_PROVENANCE_PARTIAL :
            provenance->count ? TB_SYMBOL_PROVENANCE_READY : TB_SYMBOL_PROVENANCE_ABSENT;
        return;
    }
    provenance->node = provenance->next++;
    const TbSymbolDwarfCoordinateFact_t *file = &provenance->facts[provenance->node];
    if (!file->owner)
        return;

    ProvenanceCandidate_t *candidate = allocate(provenance, 1, sizeof(*candidate), &provenance->allocation);
    if (!candidate) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    provenance->candidates[provenance->count++].owner = candidate;
    provenance->candidate = candidate;
    candidate->view.owner = provenance->graph.nodes[provenance->node].record;
    if (file->status != TB_SYMBOL_CONSTANT_FOUND) {
        finish_candidate(provenance, TB_SYMBOL_PROVENANCE_UNSUPPORTED);
        return;
    }
    candidate->view.coordinates.file = file->value;
    if (!file->value.value) {
        finish_candidate(provenance, TB_SYMBOL_PROVENANCE_ABSENT);
        return;
    }
    start_lookup(provenance, candidate->view.owner, PROVENANCE_CANDIDATE_LOOKUP);
}


static bool same_unit(TbSymbolAttributeResult_t a, TbSymbolAttributeResult_t b)
{
    return a.section_index == b.section_index && a.unit_offset == b.unit_offset &&
        a.backing.key.device == b.backing.key.device && a.backing.key.inode == b.backing.key.inode &&
        a.backing.bytes == b.backing.bytes;
}


static void coordinates(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    if (candidate->scan < provenance->graph.count * 2) {
        size_t field = candidate->scan / provenance->graph.count + 1;
        size_t node  = candidate->scan++ % provenance->graph.count;
        const TbSymbolDwarfCoordinateFact_t *fact =
            &provenance->facts[field * provenance->graph.count + node];
        if (!fact->owner)
            return;
        if (fact->status != TB_SYMBOL_CONSTANT_FOUND ||
            !same_unit(fact->value.selection, candidate->view.coordinates.file.selection)) {
            candidate->view.partial = true;
            candidate->unresolved[field] = true;
            return;
        }
        if (++candidate->matches[field] == 1) {
            if (field == 1)
                candidate->view.coordinates.line = fact->value;
            else
                candidate->view.coordinates.column = fact->value;
        }
        return;
    }

    bool column = candidate->matches[2] == 1;
    TbSymbolConstantView_t column_value = candidate->view.coordinates.column;
    candidate->view.coordinates.column_available = column;
    candidate->view.coordinate_status = candidate->unresolved[1] || candidate->unresolved[2] ?
        TB_SYMBOL_SOURCE_PREPARE_AMBIGUOUS :
        candidate->matches[1] == 1 && candidate->matches[2] <= 1 ?
        tb_symbol_source_coordinates(candidate->view.coordinates.file, candidate->view.coordinates.line,
            column ? &column_value : NULL, &candidate->view.coordinates) :
        candidate->matches[1] > 1 || candidate->matches[2] > 1 ? TB_SYMBOL_SOURCE_PREPARE_AMBIGUOUS :
        TB_SYMBOL_SOURCE_PREPARE_DEPENDENCY;
    if (provenance->request.line_section == UINT64_MAX) {
        finish_candidate(provenance, TB_SYMBOL_PROVENANCE_DEPENDENCY);
        return;
    }
    if (tb_symbol_line_reference_init(&candidate->reference, candidate->source.units,
            candidate->source.tree, candidate->source.unit_index) != TB_SYMBOL_LINE_REFERENCE_PENDING) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_LINE_REFERENCE);
        return;
    }
    provenance->phase = PROVENANCE_LINE_REFERENCE;
}


static void line_reference(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    TbSymbolLineReferenceStatus_e status = tb_symbol_line_reference_step(&candidate->reference, 256);
    if (status == TB_SYMBOL_LINE_REFERENCE_PENDING)
        return;
    if (status == TB_SYMBOL_LINE_REFERENCE_ABSENT) {
        finish_candidate(provenance, TB_SYMBOL_PROVENANCE_DEPENDENCY);
        return;
    }
    TbSymbolLineReferenceView_t reference;
    if (status != TB_SYMBOL_LINE_REFERENCE_FOUND ||
        !tb_symbol_line_reference_view(&candidate->reference, &reference)) {
        fail(provenance, status == TB_SYMBOL_LINE_REFERENCE_CONFLICT ? TB_SYMBOL_PROVENANCE_CONFLICT :
            TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_LINE_REFERENCE);
        return;
    }
    candidate->line = tb_symbol_dwarf_line_create((TbSymbolDwarfLineRequest_t) {
        .directory  = provenance->request.metadata.directory,
        .reference  = reference,
        .section    = provenance->request.line_section,
        .descriptor = provenance->request.metadata.descriptor,
        .entries    = provenance->request.line_entries,
        .fields     = provenance->request.line_fields,
        .rows       = provenance->request.line_rows,
        .files      = provenance->request.line_files
    }, provenance->construction);
    if (!candidate->line) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    provenance->phase = PROVENANCE_LINE;
}


static bool line_step(TbSymbolDwarfProvenance_t *provenance, size_t max_bytes)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    uint64_t before = tb_symbol_dwarf_line_progress(candidate->line);
    TbSymbolOutcome_e status = tb_symbol_dwarf_line_step(candidate->line, max_bytes);
    if (status == TB_SYMBOL_PENDING)
        return before != tb_symbol_dwarf_line_progress(candidate->line);
    provenance->failure.line = tb_symbol_dwarf_line_failure(candidate->line);
    if (status == TB_SYMBOL_UNSUPPORTED) {
        finish_candidate(provenance, TB_SYMBOL_PROVENANCE_UNSUPPORTED);
        return true;
    }
    if (status != TB_SYMBOL_SUCCESS || !tb_symbol_dwarf_line_view(candidate->line, &candidate->table)) {
        fail(provenance, status == TB_SYMBOL_RESOURCE_FAILURE ? TB_SYMBOL_PROVENANCE_RESOURCE :
            status == TB_SYMBOL_OPERATIONAL_FAILURE ? TB_SYMBOL_PROVENANCE_OPERATIONAL :
            TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_LINE_TABLE);
        return true;
    }
    candidate->view.partial |= candidate->table.partial;
    TbSymbolSourceFileStatus_e initialized = tb_symbol_source_file_init(&candidate->file,
        provenance->request.metadata.directory, candidate->table.reference, candidate->table.files,
        candidate->table.program, (TbSymbolSourceSections_t) {
            .line         = provenance->request.line_section,
            .strings      = provenance->request.metadata.string_section,
            .line_strings = provenance->request.metadata.line_string_section
        }, (TbSymbolSourceFileSelection_t) {
            .kind  = TB_SYMBOL_SOURCE_FILE_DECLARATION,
            .index = candidate->view.coordinates.file.value
        });
    if (initialized == TB_SYMBOL_SOURCE_FILE_MALFORMED) {
        fail(provenance, TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_LINE_TABLE);
        return true;
    }
    if (initialized == TB_SYMBOL_SOURCE_FILE_UNSUPPORTED || initialized == TB_SYMBOL_SOURCE_FILE_ABSENT) {
        finish_candidate(provenance, initialized == TB_SYMBOL_SOURCE_FILE_ABSENT ?
            TB_SYMBOL_PROVENANCE_ABSENT : TB_SYMBOL_PROVENANCE_UNSUPPORTED);
        return true;
    }
    if (initialized != TB_SYMBOL_SOURCE_FILE_PENDING) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_LINE_TABLE);
        return true;
    }
    provenance->phase = PROVENANCE_FILE;

    return true;
}


static void file_step(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    TbSymbolSourceFileStatus_e status = tb_symbol_source_file_step(&candidate->file, 256);
    if (status == TB_SYMBOL_SOURCE_FILE_PENDING)
        return;
    if (status == TB_SYMBOL_SOURCE_FILE_ABSENT || status == TB_SYMBOL_SOURCE_FILE_UNSUPPORTED) {
        finish_candidate(provenance, status == TB_SYMBOL_SOURCE_FILE_ABSENT ?
            TB_SYMBOL_PROVENANCE_ABSENT : TB_SYMBOL_PROVENANCE_UNSUPPORTED);
        return;
    }
    if (status != TB_SYMBOL_SOURCE_FILE_FOUND || !tb_symbol_source_file_view(&candidate->file,
            &candidate->view.file)) {
        fail(provenance, TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_LINE_TABLE);
        return;
    }
    candidate->view.file_available = true;
    candidate->directory = tb_symbol_text_create(provenance->request.metadata.directory,
        candidate->source.units, candidate->source.tree, (TbSymbolTextSelection_t) {
            .unit_index          = candidate->source.unit_index,
            .die_index           = 0,
            .name                = 0x1b,
            .string_section      = provenance->request.metadata.string_section,
            .line_string_section = provenance->request.metadata.line_string_section,
            .offset_section      = provenance->request.metadata.offset_section,
            .descriptor          = provenance->request.metadata.descriptor
        }, provenance->construction);
    if (!candidate->directory) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    provenance->phase = PROVENANCE_DIRECTORY;
}


static bool directory_step(TbSymbolDwarfProvenance_t *provenance, size_t max_bytes)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    uint64_t before = tb_symbol_text_progress(candidate->directory);
    TbSymbolTextOutcome_e status = tb_symbol_text_step(candidate->directory, max_bytes);
    if (status == TB_SYMBOL_TEXT_PENDING)
        return before != tb_symbol_text_progress(candidate->directory);
    if (status == TB_SYMBOL_TEXT_FOUND) {
        if (!tb_symbol_text_view(candidate->directory, &candidate->directory_view)) {
            fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_TEXT);
            return true;
        }
        candidate->strings[3]          = candidate->directory_view.text;
        candidate->directory_available = true;
        candidate->available[3]        = true;
    } else if (status != TB_SYMBOL_TEXT_ABSENT) {
        provenance->failure.text = tb_symbol_text_failure(candidate->directory);
        if (status == TB_SYMBOL_TEXT_DEPENDENCY || status == TB_SYMBOL_TEXT_UNSUPPORTED) {
            finish_candidate(provenance, status == TB_SYMBOL_TEXT_DEPENDENCY ?
                TB_SYMBOL_PROVENANCE_DEPENDENCY : TB_SYMBOL_PROVENANCE_UNSUPPORTED);
        } else {
            fail(provenance, status == TB_SYMBOL_TEXT_RESOURCE ? TB_SYMBOL_PROVENANCE_RESOURCE :
                status == TB_SYMBOL_TEXT_OPERATIONAL ? TB_SYMBOL_PROVENANCE_OPERATIONAL :
                status == TB_SYMBOL_TEXT_CONFLICT ? TB_SYMBOL_PROVENANCE_CONFLICT :
                TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_TEXT);
        }
        return true;
    }
    candidate->text   = 0;
    provenance->phase = PROVENANCE_BEGIN_STRING;

    return true;
}


static void begin_string(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    if (candidate->text == 4) {
        candidate->path   = 0;
        provenance->phase = PROVENANCE_BEGIN_PATH;
        return;
    }
    if (candidate->text == 3) {
        if (!candidate->available[3]) {
            ++candidate->text;
            return;
        }
        provenance->phase = PROVENANCE_TEXT_ALLOCATE;
        return;
    }
    TbSymbolSourceTextRef_t ref = candidate->text == 0 ? candidate->view.file.path :
        candidate->text == 1 ? candidate->view.file.directory : candidate->view.file.compilation;
    if (ref.status == TB_SYMBOL_SOURCE_TEXT_ABSENT) {
        ++candidate->text;
        return;
    }
    if (ref.status != TB_SYMBOL_SOURCE_TEXT_READY) {
        finish_candidate(provenance, ref.status == TB_SYMBOL_SOURCE_TEXT_DEPENDENCY ?
            TB_SYMBOL_PROVENANCE_DEPENDENCY : TB_SYMBOL_PROVENANCE_UNSUPPORTED);
        return;
    }
    ref.selection.descriptor = provenance->request.metadata.descriptor;
    candidate->string = tb_symbol_string_create(provenance->request.metadata.directory, ref.selection,
        provenance->construction);
    if (!candidate->string) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    provenance->phase = PROVENANCE_STRING;
}


static bool string_step(TbSymbolDwarfProvenance_t *provenance, size_t max_bytes)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    uint64_t before = tb_symbol_string_progress(candidate->string);
    TbSymbolOutcome_e status = tb_symbol_string_step(candidate->string, max_bytes);
    if (status == TB_SYMBOL_PENDING)
        return before != tb_symbol_string_progress(candidate->string);
    if (status != TB_SYMBOL_SUCCESS ||
        !tb_symbol_string_view(candidate->string, &candidate->strings[candidate->text])) {
        provenance->failure.string = tb_symbol_string_failure(candidate->string);
        fail(provenance, status == TB_SYMBOL_OPERATIONAL_FAILURE ? TB_SYMBOL_PROVENANCE_OPERATIONAL :
            status == TB_SYMBOL_RESOURCE_FAILURE ? TB_SYMBOL_PROVENANCE_RESOURCE :
            TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_TEXT);
        return true;
    }
    candidate->available[candidate->text] = true;
    tb_symbol_string_destroy(candidate->string);
    candidate->string = NULL;
    provenance->phase = PROVENANCE_TEXT_ALLOCATE;

    return true;
}


static void text_allocate(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    uint64_t bytes = candidate->strings[candidate->text].bytes;
    if (bytes >= SIZE_MAX || candidate->text_bytes > provenance->request.metadata.text_bytes ||
        bytes + 1 > provenance->request.metadata.text_bytes - candidate->text_bytes) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    candidate->texts[candidate->text] = allocate(provenance, (size_t)bytes + 1, 1, &candidate->allocation);
    if (!candidate->texts[candidate->text]) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    candidate->text_bytes += (size_t)bytes + 1;
    candidate->lengths[candidate->text] = (size_t)bytes;
    candidate->copied = 0;
    if (!candidate->reader) {
        candidate->reader = tb_symbol_file_create(provenance->request.metadata.directory.backing,
            provenance->request.metadata.descriptor, provenance->construction);
        if (!candidate->reader) {
            fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
            return;
        }
    }
    provenance->phase = PROVENANCE_TEXT_REQUEST;
}


static void text_request(TbSymbolDwarfProvenance_t *provenance, size_t max_bytes)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    TbSymbolStringView_t string = candidate->strings[candidate->text];
    size_t remaining = candidate->lengths[candidate->text] - candidate->copied;
    if (!remaining) {
        ++candidate->text;
        provenance->phase = PROVENANCE_BEGIN_STRING;
        return;
    }
    TbSymbolSectionsView_t directory = provenance->request.metadata.directory;
    uint64_t offset;
    if (!string.section_index || string.section_index >= directory.count ||
        !tb_symbol_add(directory.entries[string.section_index].header.offset, string.offset, &offset) ||
        !tb_symbol_add(offset, candidate->copied, &offset) ||
        !tb_symbol_file_request(candidate->reader, (TbSymbolFileRange_t) {
            .offset = offset,
            .bytes  = remaining < max_bytes ? remaining : max_bytes
        })) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_TEXT);
        return;
    }
    provenance->phase = PROVENANCE_TEXT_READ;
}


static bool text_read(TbSymbolDwarfProvenance_t *provenance, size_t max_bytes)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    uint64_t before = tb_symbol_file_progress(candidate->reader);
    TbSymbolOutcome_e status = tb_symbol_file_step(candidate->reader, max_bytes);
    if (status == TB_SYMBOL_PENDING)
        return before != tb_symbol_file_progress(candidate->reader);
    if (status != TB_SYMBOL_SUCCESS || !tb_symbol_file_view(candidate->reader, &provenance->input)) {
        provenance->failure.read = tb_symbol_file_failure(candidate->reader);
        fail(provenance, TB_SYMBOL_PROVENANCE_OPERATIONAL, TB_SYMBOL_PROVENANCE_TEXT);
        return true;
    }
    provenance->input_copied = 0;
    provenance->phase = PROVENANCE_TEXT_COPY;

    return true;
}


static void text_copy(TbSymbolDwarfProvenance_t *provenance, size_t max_bytes)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    size_t remaining = candidate->lengths[candidate->text] - candidate->copied;
    if (!provenance->input.bytes || provenance->input_copied > provenance->input.bytes ||
        provenance->input.bytes - provenance->input_copied > remaining) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_TEXT);
        return;
    }

    size_t bytes = provenance->input.bytes - provenance->input_copied;
    if (bytes > max_bytes)
        bytes = max_bytes;
    memcpy(candidate->texts[candidate->text] + candidate->copied,
        provenance->input.data + provenance->input_copied, bytes);
    candidate->copied += bytes;
    provenance->input_copied += bytes;
    if (provenance->input_copied == provenance->input.bytes)
        provenance->phase = PROVENANCE_TEXT_REQUEST;
}


static TbSymbolSourcePathText_t path_text(const ProvenanceCandidate_t *candidate, unsigned index)
{
    return (TbSymbolSourcePathText_t) {
        .data  = candidate->texts[index],
        .bytes = candidate->lengths[index]
    };
}


static void begin_path(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    bool alternate = candidate->table.files.header.version == 5 && candidate->directory_available;
    if (candidate->path == (alternate ? 2U : 1U)) {
        TbSymbolSourceContextStatus_e status = tb_symbol_source_context_init(&candidate->context,
            candidate->view.file, candidate->choices[0], alternate ? &candidate->choices[1] : NULL,
            candidate->directory_available ? &candidate->directory_view : NULL, SIZE_MAX);
        if (status != TB_SYMBOL_SOURCE_CONTEXT_PENDING) {
            fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_CONTEXT);
            return;
        }
        provenance->phase = PROVENANCE_CONTEXT;
        return;
    }
    unsigned index = candidate->path * 2;
    size_t capacity = 4;
    for (unsigned i = 0; i < 4; ++i) {
        if (candidate->lengths[i] > SIZE_MAX - capacity) {
            fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
            return;
        }
        capacity += candidate->lengths[i];
    }
    if (provenance->request.image_directory.bytes > SIZE_MAX - capacity) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    capacity += provenance->request.image_directory.bytes;
    if (capacity > provenance->request.path_bytes)
        capacity = provenance->request.path_bytes;
    candidate->buffers[index] = allocate(provenance, capacity, 1, &candidate->allocation);
    candidate->buffers[index + 1] = allocate(provenance, capacity, 1, &candidate->allocation);
    if (!candidate->buffers[index] || !candidate->buffers[index + 1]) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_ALLOCATION);
        return;
    }
    bool legacy = candidate->table.files.header.version < 5;
    TbSymbolSourcePathStatus_e status = tb_symbol_source_path_init(&candidate->paths[candidate->path],
        (TbSymbolSourcePathRequest_t) {
            .file              = path_text(candidate, 0),
            .directory         = path_text(candidate, 1),
            .compilation       = path_text(candidate, legacy || candidate->path ? 3 : 2),
            .image_directory   = provenance->request.image_directory,
            .selected_rule     = SIZE_MAX,
            .directory_current = candidate->view.file.directory_current,
            .directory_unknown = !candidate->view.file.directory_available
        }, candidate->buffers[index], capacity, candidate->buffers[index + 1], capacity);
    if (status != TB_SYMBOL_SOURCE_PATH_PENDING && status != TB_SYMBOL_SOURCE_PATH_DEPENDENCY) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_PATH);
        return;
    }
    provenance->phase = PROVENANCE_PATH;
}


static void path_step(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    TbSymbolSourcePath_t *path = &candidate->paths[candidate->path];
    TbSymbolSourcePathStatus_e status = tb_symbol_source_path_step(path, 256);
    if (status == TB_SYMBOL_SOURCE_PATH_PENDING)
        return;
    if (status != TB_SYMBOL_SOURCE_PATH_COMPLETE && status != TB_SYMBOL_SOURCE_PATH_DEPENDENCY &&
        status != TB_SYMBOL_SOURCE_PATH_AMBIGUOUS) {
        fail(provenance, status == TB_SYMBOL_SOURCE_PATH_RESOURCE ? TB_SYMBOL_PROVENANCE_RESOURCE :
            TB_SYMBOL_PROVENANCE_MALFORMED, TB_SYMBOL_PROVENANCE_PATH);
        return;
    }
    candidate->choices[candidate->path].status = status;
    if (!tb_symbol_source_path_view(path, &candidate->choices[candidate->path].path)) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_PATH);
        return;
    }
    if (!candidate->choices[candidate->path].path.recorded_bytes) {
        finish_candidate(provenance, TB_SYMBOL_PROVENANCE_DEPENDENCY);
        return;
    }
    ++candidate->path;
    provenance->phase = PROVENANCE_BEGIN_PATH;
}


static void context_step(TbSymbolDwarfProvenance_t *provenance)
{
    ProvenanceCandidate_t *candidate = provenance->candidate;
    TbSymbolSourceContextStatus_e status = tb_symbol_source_context_step(&candidate->context, 256);
    if (status == TB_SYMBOL_SOURCE_CONTEXT_PENDING)
        return;
    if (!tb_symbol_source_context_view(&candidate->context, &candidate->view.context)) {
        fail(provenance, TB_SYMBOL_PROVENANCE_INVALID, TB_SYMBOL_PROVENANCE_CONTEXT);
        return;
    }
    candidate->view.context_available = true;
    finish_candidate(provenance, status == TB_SYMBOL_SOURCE_CONTEXT_READY ? TB_SYMBOL_PROVENANCE_READY :
        status == TB_SYMBOL_SOURCE_CONTEXT_DEPENDENCY ? TB_SYMBOL_PROVENANCE_DEPENDENCY :
        TB_SYMBOL_PROVENANCE_PARTIAL);
}


TbSymbolDwarfProvenanceStatus_e tb_symbol_dwarf_provenance_step(TbSymbolDwarfProvenance_t *provenance,
    size_t max_bytes)
{
    if (!provenance || provenance->retiring || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_PROVENANCE_INVALID;
    if (!dependencies(provenance)) {
        fail(provenance, TB_SYMBOL_PROVENANCE_DEPENDENCY, TB_SYMBOL_PROVENANCE_LOOKUP);
        return provenance->status;
    }
    if (provenance->status != TB_SYMBOL_PROVENANCE_PENDING)
        return provenance->status;
    if (provenance->progress == UINT64_MAX) {
        fail(provenance, TB_SYMBOL_PROVENANCE_RESOURCE, TB_SYMBOL_PROVENANCE_PROGRESS);
        return provenance->status;
    }

    bool advanced = true;
    switch (provenance->phase) {
    case PROVENANCE_ALLOCATE: allocate_fields(provenance); break;
    case PROVENANCE_BEGIN_FIELD: begin_field(provenance); break;
    case PROVENANCE_OWNERS: owners(provenance); break;
    case PROVENANCE_OWNER_LOOKUP:
    case PROVENANCE_VALUE_LOOKUP:
    case PROVENANCE_CANDIDATE_LOOKUP: lookup(provenance); break;
    case PROVENANCE_FIND_OWNER: find_owner(provenance); break;
    case PROVENANCE_CONSTANT: constant(provenance); break;
    case PROVENANCE_NEXT_CANDIDATE: next_candidate(provenance); break;
    case PROVENANCE_COORDINATES: coordinates(provenance); break;
    case PROVENANCE_LINE_REFERENCE: line_reference(provenance); break;
    case PROVENANCE_LINE: advanced = line_step(provenance, max_bytes); break;
    case PROVENANCE_FILE: file_step(provenance); break;
    case PROVENANCE_DIRECTORY: advanced = directory_step(provenance, max_bytes); break;
    case PROVENANCE_BEGIN_STRING: begin_string(provenance); break;
    case PROVENANCE_STRING: advanced = string_step(provenance, max_bytes); break;
    case PROVENANCE_TEXT_ALLOCATE: text_allocate(provenance); break;
    case PROVENANCE_TEXT_REQUEST: text_request(provenance, max_bytes); break;
    case PROVENANCE_TEXT_READ: advanced = text_read(provenance, max_bytes); break;
    case PROVENANCE_TEXT_COPY: text_copy(provenance, max_bytes); break;
    case PROVENANCE_BEGIN_PATH: begin_path(provenance); break;
    case PROVENANCE_PATH: path_step(provenance); break;
    case PROVENANCE_CONTEXT: context_step(provenance); break;
    }
    if (advanced)
        ++provenance->progress;

    return provenance->status;
}


bool tb_symbol_dwarf_provenance_view(const TbSymbolDwarfProvenance_t *provenance,
    TbSymbolDwarfProvenanceView_t *view)
{
    if (!provenance || !view || provenance->retiring || !dependencies(provenance) ||
        (provenance->status != TB_SYMBOL_PROVENANCE_READY &&
         provenance->status != TB_SYMBOL_PROVENANCE_PARTIAL &&
         provenance->status != TB_SYMBOL_PROVENANCE_ABSENT)) {
        return false;
    }
    *view = (TbSymbolDwarfProvenanceView_t) {
        .capture    = provenance->semantic.capture,
        .selected   = provenance->semantic.selected,
        .graph      = provenance->graph,
        .facts      = provenance->facts,
        .slots      = provenance->slots,
        .nodes      = provenance->graph.count,
        .candidates = provenance->count
    };

    return true;
}


bool tb_symbol_dwarf_provenance_candidate(const TbSymbolDwarfProvenance_t *provenance, size_t index,
    TbSymbolDwarfProvenanceCandidate_t *candidate)
{
    TbSymbolDwarfProvenanceView_t view;
    if (!candidate || !tb_symbol_dwarf_provenance_view(provenance, &view) || index >= provenance->count)
        return false;
    *candidate = provenance->candidates[index].owner->view;

    return true;
}


bool tb_symbol_dwarf_provenance_program(const TbSymbolDwarfProvenance_t *provenance, size_t index,
    TbSymbolDwarfLineView_t *program)
{
    TbSymbolDwarfProvenanceView_t view;
    if (!program || !tb_symbol_dwarf_provenance_view(provenance, &view) || index >= provenance->count)
        return false;

    const ProvenanceCandidate_t *candidate = provenance->candidates[index].owner;
    TbSymbolDwarfLineView_t complete;
    if (!candidate || !candidate->view.file_available || !candidate->view.context_available ||
        candidate->view.partial || !candidate->line ||
        !tb_symbol_dwarf_line_view(candidate->line, &complete) || complete.partial)
        return false;
    *program = complete;
    return true;
}


TbSymbolDwarfProvenanceFailure_t tb_symbol_dwarf_provenance_failure(
    const TbSymbolDwarfProvenance_t *provenance)
{
    return provenance ? provenance->failure : (TbSymbolDwarfProvenanceFailure_t) {0};
}


bool tb_symbol_dwarf_provenance_cancel(TbSymbolDwarfProvenance_t *provenance)
{
    if (!provenance || provenance->retiring || provenance->status != TB_SYMBOL_PROVENANCE_PENDING)
        return false;
    provenance->status = TB_SYMBOL_PROVENANCE_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_provenance_progress(const TbSymbolDwarfProvenance_t *provenance)
{
    return provenance ? provenance->progress : 0;
}


static void destroy_candidate(TbSymbolDwarfProvenance_t *provenance, ProvenanceCandidate_t *candidate)
{
    tb_symbol_source_context_discard(&candidate->context);
    for (unsigned i = 0; i < 2; ++i)
        tb_symbol_source_path_discard(&candidate->paths[i]);
    tb_symbol_source_file_discard(&candidate->file);
    tb_symbol_line_reference_discard(&candidate->reference);
    tb_symbol_string_destroy(candidate->string);
    tb_symbol_text_destroy(candidate->directory);
    tb_symbol_file_destroy(candidate->reader);
    tb_symbol_dwarf_line_destroy(candidate->line);
    for (unsigned i = 0; i < 4; ++i) {
        free(candidate->buffers[i]);
        free(candidate->texts[i]);
    }
    (void)tb_symbol_budget_release(provenance->construction, candidate->allocation);
    free(candidate);
}


bool tb_symbol_dwarf_provenance_discard(TbSymbolDwarfProvenance_t *provenance)
{
    if (!provenance)
        return true;

    provenance->retiring = true;
    if (provenance->retire < provenance->count) {
        destroy_candidate(provenance, provenance->candidates[provenance->retire++].owner);
        return false;
    }
    free(provenance->candidates);
    free(provenance->facts);
    free(provenance->slots);
    (void)tb_symbol_budget_release(provenance->construction, provenance->allocation + sizeof(*provenance));
    free(provenance);

    return true;
}
