#include "symbol/dwarf_references.h"

#include <stdlib.h>

typedef enum {
    REFERENCES_ALLOCATE,
    REFERENCES_OWNERS,
    REFERENCES_OWNER_LOOKUP,
    REFERENCES_FIND,
    REFERENCES_VALUE_LOOKUP,
    REFERENCES_ASSOCIATION,
    REFERENCES_TARGET_LOOKUP
} ReferencesPhase_e;

struct tb_symbol_dwarf_references {
    TbSymbolDwarfReferencesRequest_t  request;
    TbSymbolBudget_t                 *construction;
    TbSymbolArtifactCapture_t         capture;
    TbSymbolGraphView_t               graph;
    TbSymbolInherit_t                 owners;
    TbSymbolInheritSlot_t            *slots;
    TbSymbolInheritedReferenceFact_t *facts;
    TbSymbolInheritedReferenceFact_t  candidate;
    TbSymbolDwarfSourceLookup_t       lookup;
    TbSymbolDwarfSourceView_t         source;
    TbSymbolDwarfReferencesFailure_t  failure;
    size_t                            next;
    size_t                            count;
    size_t                            association;
    size_t                            info_scope;
    size_t                            allocation;
    uint64_t                          progress;
    ReferencesPhase_e                 phase;
    TbSymbolDwarfReferencesStatus_e   status;
};

static bool same_capture(TbSymbolArtifactCapture_t left, TbSymbolArtifactCapture_t right)
{
    return left.context == right.context && left.revision == right.revision &&
        left.content == right.content && left.content_revision == right.content_revision &&
        left.slot == right.slot && left.backing.bytes == right.backing.bytes &&
        left.backing.key.device == right.backing.key.device &&
        left.backing.key.inode == right.backing.key.inode;
}


static bool dependencies(const TbSymbolDwarfReferences_t *references)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;

    return tb_symbol_dwarf_sources_capture(references->request.sources, &capture) &&
        tb_symbol_dwarf_semantics_view(references->request.semantics, &semantic) &&
        same_capture(capture, references->capture) && same_capture(capture, semantic.capture);
}


static void fail(TbSymbolDwarfReferences_t *references, TbSymbolDwarfReferencesStatus_e status,
    TbSymbolDwarfReferencesStage_e stage)
{
    references->status              = status;
    references->failure.stage       = stage;
    references->failure.node        = references->candidate.node_index;
    references->failure.association = references->association;
}


static void reference_failure(TbSymbolDwarfReferences_t *references, TbSymbolReferenceStatus_e status,
    TbSymbolDwarfReferencesStage_e stage)
{
    TbSymbolDwarfReferencesStatus_e outcome = TB_SYMBOL_DWARF_REFERENCES_INVALID;
    switch (status) {
    case TB_SYMBOL_REFERENCE_DEPENDENCY:
    case TB_SYMBOL_REFERENCE_MISSING_TYPE: outcome = TB_SYMBOL_DWARF_REFERENCES_DEPENDENCY; break;
    case TB_SYMBOL_REFERENCE_COVERAGE:
    case TB_SYMBOL_REFERENCE_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_REFERENCES_UNSUPPORTED; break;
    case TB_SYMBOL_REFERENCE_CONFLICT: outcome = TB_SYMBOL_DWARF_REFERENCES_CONFLICT; break;
    case TB_SYMBOL_REFERENCE_RANGE:
    case TB_SYMBOL_REFERENCE_NOT_REFERENCE:
    case TB_SYMBOL_REFERENCE_MISSING_DIE: outcome = TB_SYMBOL_DWARF_REFERENCES_MALFORMED; break;
    default: break;
    }
    references->failure.reference_status = status;
    fail(references, outcome, stage);
}


TbSymbolDwarfReferences_t *tb_symbol_dwarf_references_create(TbSymbolDwarfReferencesRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;
    if (!construction || (request.association_count && !request.associations) ||
        request.association_count > SIZE_MAX / sizeof(*request.associations) ||
        (request.field != TB_SYMBOL_INHERIT_TYPE && request.field != TB_SYMBOL_INHERIT_OBJECT_POINTER) ||
        !tb_symbol_dwarf_sources_capture(request.sources, &capture) ||
        !tb_symbol_dwarf_semantics_view(request.semantics, &semantic) ||
        !same_capture(capture, semantic.capture) || !semantic.scopes.node_count) {
        return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfReferences_t)))
        return NULL;

    TbSymbolDwarfReferences_t *references = calloc(1, sizeof(*references));
    if (!references) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfReferences_t));
        return NULL;
    }
    references->request      = request;
    references->construction = construction;
    references->capture      = capture;
    references->graph        = semantic.scopes.nodes[0].relationships;

    return references;
}


static void allocate(TbSymbolDwarfReferences_t *references)
{
    size_t count = references->graph.count;
    size_t stride = sizeof(*references->slots) + sizeof(*references->facts);
    if (!count || count > (SIZE_MAX - sizeof(*references)) / stride ||
        !tb_symbol_budget_reserve(references->construction, count * stride)) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_RESOURCE, TB_SYMBOL_DWARF_REFERENCES_ALLOCATION);
        return;
    }
    references->allocation = count * stride;
    references->slots = calloc(count, sizeof(*references->slots));
    references->facts = calloc(count, sizeof(*references->facts));
    if (!references->slots || !references->facts) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_RESOURCE, TB_SYMBOL_DWARF_REFERENCES_ALLOCATION);
        return;
    }
    if (tb_symbol_inherit_init(&references->owners, references->graph, references->request.field,
            references->slots, count) != TB_SYMBOL_INHERIT_PENDING) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_OWNERS);
        return;
    }
    references->phase = REFERENCES_OWNERS;
}


static void start_lookup(TbSymbolDwarfReferences_t *references, TbSymbolReferenceTarget_t record,
    ReferencesPhase_e phase)
{
    references->failure.record = record;
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_record_init(&references->lookup,
        references->request.sources, record);
    if (status != TB_SYMBOL_REFERENCE_PENDING) {
        reference_failure(references, status, TB_SYMBOL_DWARF_REFERENCES_SOURCE);
        return;
    }
    references->phase = phase;
}


static void owners(TbSymbolDwarfReferences_t *references, size_t max_steps)
{
    TbSymbolInheritStatus_e status = tb_symbol_inherit_step(&references->owners, max_steps);
    if (status == TB_SYMBOL_INHERIT_PENDING)
        return;
    if (status == TB_SYMBOL_INHERIT_SOURCE) {
        TbSymbolInheritNeed_t need;
        if (!tb_symbol_inherit_need(&references->owners, &need)) {
            fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_OWNERS);
            return;
        }
        start_lookup(references, need.record, REFERENCES_OWNER_LOOKUP);
    } else if (status == TB_SYMBOL_INHERIT_ABSENT) {
        references->status = TB_SYMBOL_DWARF_REFERENCES_ABSENT;
    } else if (status == TB_SYMBOL_INHERIT_UNIQUE || status == TB_SYMBOL_INHERIT_MULTIPLE) {
        references->phase = REFERENCES_FIND;
    } else {
        (void)tb_symbol_inherit_failure(&references->owners, &references->failure.inheritance);
        TbSymbolDwarfReferencesStatus_e outcome = status == TB_SYMBOL_INHERIT_CONFLICT ?
            TB_SYMBOL_DWARF_REFERENCES_CONFLICT : status == TB_SYMBOL_INHERIT_DEPENDENCY ?
            TB_SYMBOL_DWARF_REFERENCES_DEPENDENCY : status == TB_SYMBOL_INHERIT_RESOURCE ?
            TB_SYMBOL_DWARF_REFERENCES_RESOURCE : status == TB_SYMBOL_INHERIT_UNSUPPORTED ?
            TB_SYMBOL_DWARF_REFERENCES_UNSUPPORTED : TB_SYMBOL_DWARF_REFERENCES_INVALID;
        fail(references, outcome, TB_SYMBOL_DWARF_REFERENCES_OWNERS);
    }
}


static void find_owner(TbSymbolDwarfReferences_t *references)
{
    if (references->next == references->graph.count) {
        references->status = TB_SYMBOL_DWARF_REFERENCES_FOUND;
        return;
    }
    TbSymbolInheritOwner_t owner;
    size_t index = references->next++;
    if (!tb_symbol_inherit_owner(&references->owners, index, &owner))
        return;
    references->candidate = (TbSymbolInheritedReferenceFact_t) {
        .node_index = index,
        .selection  = owner.selection,
        .attribute  = owner.attribute
    };
    start_lookup(references, references->graph.nodes[index].record, REFERENCES_VALUE_LOOKUP);
}


static void accept(TbSymbolDwarfReferences_t *references, TbSymbolReferenceTarget_t record)
{
    if (references->count >= references->graph.count) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_TARGET);
        return;
    }
    references->candidate.target = record;
    references->facts[references->count++] = references->candidate;
    references->phase = REFERENCES_FIND;
}


static void prepare(TbSymbolDwarfReferences_t *references, TbSymbolReferenceTarget_t record)
{
    const TbSymbolDwarfSourceView_t *source = &references->source;
    if (!source->tree.entries || record.entry_index >= source->tree.count ||
        references->candidate.node_index >= references->graph.count) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_SOURCE);
        return;
    }
    const TbSymbolGraphNode_t *node = &references->graph.nodes[references->candidate.node_index];
    const TbSymbolDieEntry_t *entry = &source->tree.entries[record.entry_index];
    uint64_t index = references->candidate.selection.first_index;
    if (!tb_symbol_graph_node_matches(node, source->units, source->tree, source->unit_index) ||
        index < entry->first_attribute || index - entry->first_attribute >= entry->attribute_count ||
        index >= source->tree.attribute_count || !source->tree.attributes ||
        source->tree.attributes[index].name != references->request.field) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_ATTRIBUTE);
        return;
    }
    TbSymbolReferenceSelection_t selection = {
        .unit_index      = source->unit_index,
        .die_index       = record.entry_index,
        .attribute_index = index - entry->first_attribute
    };
    TbSymbolReferenceStatus_e status = tb_symbol_reference_prepare(source->units, source->tree, selection,
        &references->candidate.reference);
    references->failure.reference = references->candidate.reference;
    if (status != TB_SYMBOL_REFERENCE_READY) {
        reference_failure(references, status, TB_SYMBOL_DWARF_REFERENCES_ATTRIBUTE);
        return;
    }
    TbSymbolReference_t reference = references->candidate.reference;
    if (reference.kind == TB_SYMBOL_REFERENCE_UNIT) {
        TbSymbolReferenceTarget_t target;
        status = tb_symbol_reference_unit(reference, source->tree, &target);
        if (status == TB_SYMBOL_REFERENCE_FOUND)
            accept(references, target);
        else
            reference_failure(references, status, TB_SYMBOL_DWARF_REFERENCES_TARGET);
    } else if (reference.kind == TB_SYMBOL_REFERENCE_SIGNATURE) {
        status = tb_symbol_dwarf_source_type_init(&references->lookup,
            references->request.sources, reference);
        if (status == TB_SYMBOL_REFERENCE_PENDING)
            references->phase = REFERENCES_TARGET_LOOKUP;
        else
            reference_failure(references, status, TB_SYMBOL_DWARF_REFERENCES_TARGET);
    } else if (reference.kind == TB_SYMBOL_REFERENCE_INFO) {
        references->association = 0;
        references->info_scope  = SIZE_MAX;
        references->phase       = REFERENCES_ASSOCIATION;
    } else {
        reference_failure(references, TB_SYMBOL_REFERENCE_UNSUPPORTED, TB_SYMBOL_DWARF_REFERENCES_TARGET);
    }
}


static void lookup(TbSymbolDwarfReferences_t *references, size_t max_steps)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_lookup_step(&references->lookup,
        (unsigned)max_steps);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    TbSymbolReferenceTarget_t record;
    if (status != TB_SYMBOL_REFERENCE_FOUND ||
        !tb_symbol_dwarf_source_lookup_view(&references->lookup, &references->source, &record)) {
        reference_failure(references, status, references->phase == REFERENCES_TARGET_LOOKUP ?
            TB_SYMBOL_DWARF_REFERENCES_TARGET : TB_SYMBOL_DWARF_REFERENCES_SOURCE);
        return;
    }
    if (references->phase == REFERENCES_TARGET_LOOKUP) {
        accept(references, record);
    } else if (references->phase == REFERENCES_VALUE_LOOKUP) {
        prepare(references, record);
    } else {
        if (tb_symbol_inherit_source(&references->owners, &references->source.units,
                &references->source.tree, references->source.unit_index) != TB_SYMBOL_INHERIT_PENDING) {
            fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_SOURCE);
            return;
        }
        references->phase = REFERENCES_OWNERS;
    }
}


static void association(TbSymbolDwarfReferences_t *references)
{
    if (references->association < references->request.association_count) {
        TbSymbolDwarfInfoAssociation_t binding = references->request.associations[references->association++];
        if (binding.source_scope == references->source.scope_index) {
            if (references->info_scope != SIZE_MAX) {
                fail(references, TB_SYMBOL_DWARF_REFERENCES_CONFLICT, TB_SYMBOL_DWARF_REFERENCES_ASSOCIATION);
                return;
            }
            references->info_scope = binding.info_scope;
        }
        return;
    }
    TbSymbolDwarfSourceScope_t scope;
    if (references->info_scope == SIZE_MAX ||
        !tb_symbol_dwarf_sources_scope(references->request.sources, references->info_scope, &scope) ||
        scope.availability != TB_SYMBOL_SOURCE_AVAILABLE || scope.selection.kind != TB_SYMBOL_DWARF_INFO) {
        reference_failure(references, TB_SYMBOL_REFERENCE_DEPENDENCY, TB_SYMBOL_DWARF_REFERENCES_ASSOCIATION);
        return;
    }
    TbSymbolReferenceNeed_t need;
    TbSymbolReferenceStatus_e status = tb_symbol_reference_info(references->candidate.reference, scope.units,
        &need);
    if (status != TB_SYMBOL_REFERENCE_READY) {
        reference_failure(references, status, TB_SYMBOL_DWARF_REFERENCES_TARGET);
        return;
    }
    start_lookup(references, (TbSymbolReferenceTarget_t) {
        .backing       = need.backing,
        .section_index = need.section_index,
        .unit_offset   = need.unit_offset,
        .record_offset = need.record_offset,
        .entry_index   = UINT64_MAX
    }, REFERENCES_TARGET_LOOKUP);
}


TbSymbolDwarfReferencesStatus_e tb_symbol_dwarf_references_step(TbSymbolDwarfReferences_t *references,
    size_t max_steps)
{
    if (!references || !max_steps || max_steps > 256)
        return TB_SYMBOL_DWARF_REFERENCES_INVALID;
    if (!dependencies(references)) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_DEPENDENCY, TB_SYMBOL_DWARF_REFERENCES_SOURCE);
        return references->status;
    }
    if (references->status != TB_SYMBOL_DWARF_REFERENCES_PENDING)
        return references->status;
    if (references->progress == UINT64_MAX) {
        fail(references, TB_SYMBOL_DWARF_REFERENCES_INVALID, TB_SYMBOL_DWARF_REFERENCES_PROGRESS);
        return references->status;
    }

    switch (references->phase) {
    case REFERENCES_ALLOCATE: allocate(references); break;
    case REFERENCES_OWNERS: owners(references, max_steps); break;
    case REFERENCES_FIND: find_owner(references); break;
    case REFERENCES_OWNER_LOOKUP:
    case REFERENCES_VALUE_LOOKUP:
    case REFERENCES_TARGET_LOOKUP: lookup(references, max_steps); break;
    case REFERENCES_ASSOCIATION: association(references); break;
    }
    ++references->progress;

    return references->status;
}


bool tb_symbol_dwarf_references_view(const TbSymbolDwarfReferences_t *references,
    TbSymbolInheritedReferenceView_t *view)
{
    if (!references || !view || !dependencies(references) ||
        (references->status != TB_SYMBOL_DWARF_REFERENCES_FOUND &&
         references->status != TB_SYMBOL_DWARF_REFERENCES_ABSENT)) {
        return false;
    }
    *view = (TbSymbolInheritedReferenceView_t) {
        .selected = references->graph.nodes[0].record,
        .graph    = references->graph,
        .slots    = references->slots,
        .facts    = references->facts,
        .count    = references->count,
        .name     = references->request.field
    };

    return true;
}


TbSymbolDwarfReferencesFailure_t tb_symbol_dwarf_references_failure(
    const TbSymbolDwarfReferences_t *references)
{
    return references ? references->failure : (TbSymbolDwarfReferencesFailure_t) {0};
}


bool tb_symbol_dwarf_references_cancel(TbSymbolDwarfReferences_t *references)
{
    if (!references || references->status != TB_SYMBOL_DWARF_REFERENCES_PENDING)
        return false;
    references->status = TB_SYMBOL_DWARF_REFERENCES_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_references_progress(const TbSymbolDwarfReferences_t *references)
{
    return references ? references->progress : 0;
}


void tb_symbol_dwarf_references_destroy(TbSymbolDwarfReferences_t *references)
{
    if (!references)
        return;
    free(references->facts);
    free(references->slots);
    (void)tb_symbol_budget_release(references->construction, references->allocation + sizeof(*references));
    free(references);
}
