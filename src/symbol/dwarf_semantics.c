#include "symbol/dwarf_semantics.h"

#include <stdlib.h>

typedef struct semantic_proof {
    struct semantic_proof  *next;
    TbSymbolGraphNode_t     *nodes;
    TbSymbolContextAnchor_t *anchors;
    TbSymbolGraphView_t      graph;
    TbSymbolContextView_t    contexts;
    size_t                  bytes;
} SemanticProof_t;

typedef enum {
    SEMANTIC_ASSOCIATIONS,
    SEMANTIC_LOOKUP,
    SEMANTIC_ENTITY,
    SEMANTIC_ALLOCATE,
    SEMANTIC_SCOPE,
    SEMANTIC_PROOF,
    SEMANTIC_GRAPH,
    SEMANTIC_CONTEXT,
    SEMANTIC_RETAIN,
    SEMANTIC_COPY,
    SEMANTIC_INFO,
    SEMANTIC_TARGET,
    SEMANTIC_LOCALITY_INIT,
    SEMANTIC_LOCALITY,
    SEMANTIC_INLINE_INIT,
    SEMANTIC_INLINE
} SemanticPhase_e;

typedef enum {
    LOOKUP_ROOT,
    LOOKUP_GRAPH_SOURCE,
    LOOKUP_GRAPH_TARGET,
    LOOKUP_CONTEXT
} SemanticLookup_e;

struct tb_symbol_dwarf_semantics {
    TbSymbolDwarfSemanticsRequest_t request;
    TbSymbolBudget_t              *construction;
    TbSymbolDwarfSourceCoverage_t   coverage;
    TbSymbolDwarfSemanticView_t     view;
    TbSymbolDwarfSemanticFailure_t  failure;
    TbSymbolDwarfSourceLookup_t     lookup;
    TbSymbolDwarfSourceView_t       current;
    TbSymbolDwarfSourceScope_t      info;
    TbSymbolEntity_t               entity;
    TbSymbolScope_t                scope;
    TbSymbolGraph_t                graph;
    TbSymbolGraphNeed_t            graph_need;
    TbSymbolContext_t              context;
    TbSymbolLocality_t             locality;
    TbSymbolInlineScope_t          inline_scope;
    TbSymbolScopeNode_t           *nodes;
    TbSymbolScopeEdge_t           *edges;
    TbSymbolLocalitySlot_t        *slots;
    TbSymbolInlineScopeFact_t     *facts;
    TbSymbolGraphNode_t           *graph_nodes;
    TbSymbolContextAnchor_t       *context_anchors;
    SemanticProof_t              *proofs;
    SemanticProof_t              *active;
    size_t                        node_capacity;
    size_t                        edge_capacity;
    size_t                        graph_capacity;
    size_t                        inline_capacity;
    size_t                        array_bytes;
    size_t                        copied_nodes;
    size_t                        copied_anchors;
    size_t                        association;
    size_t                        comparing;
    uint64_t                      progress;
    SemanticPhase_e               phase;
    SemanticLookup_e              purpose;
    TbSymbolDwarfSemanticStatus_e  status;
    bool                          has_info;
    bool                          retiring;
};

static void fail(TbSymbolDwarfSemantics_t *semantics, TbSymbolDwarfSemanticStatus_e status,
    TbSymbolDwarfSemanticStage_e stage)
{
    semantics->status        = status;
    semantics->failure.stage = stage;
}


static TbSymbolDwarfSemanticStatus_e reference_status(TbSymbolReferenceStatus_e status)
{
    if (status == TB_SYMBOL_REFERENCE_UNSUPPORTED || status == TB_SYMBOL_REFERENCE_COVERAGE)
        return TB_SYMBOL_SEMANTIC_UNSUPPORTED;
    if (status == TB_SYMBOL_REFERENCE_CONFLICT)
        return TB_SYMBOL_SEMANTIC_CONFLICT;
    if (status == TB_SYMBOL_REFERENCE_INVALID)
        return TB_SYMBOL_SEMANTIC_INVALID;
    return TB_SYMBOL_SEMANTIC_DEPENDENCY;
}


static void start_lookup(TbSymbolDwarfSemantics_t *semantics, TbSymbolReferenceTarget_t record,
    SemanticLookup_e purpose)
{
    semantics->failure.record = record;
    semantics->purpose = purpose;
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_record_init(&semantics->lookup,
        semantics->request.sources, record);
    if (status != TB_SYMBOL_REFERENCE_PENDING) {
        semantics->failure.lookup_status = status;
        fail(semantics, reference_status(status), TB_SYMBOL_SEMANTIC_LOOKUP);
        return;
    }
    semantics->phase = SEMANTIC_LOOKUP;
}


TbSymbolDwarfSemantics_t *tb_symbol_dwarf_semantics_create(TbSymbolDwarfSemanticsRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSourceCoverage_t coverage;
    if (!construction || !tb_symbol_dwarf_sources_capture(request.sources, &capture) ||
        !tb_symbol_dwarf_sources_coverage(request.sources, &coverage) ||
        (request.association_count && !request.associations) || request.association_count > coverage.scopes ||
        !request.limits.scope_nodes || !request.limits.scope_edges || !request.limits.relationship_nodes ||
        !request.limits.inline_facts || !request.selected.section_index ||
        request.selected.unit_offset > request.selected.record_offset ||
        request.selected.record_offset >= capture.backing.bytes ||
        request.selected.backing.bytes != capture.backing.bytes ||
        request.selected.backing.key.device != capture.backing.key.device ||
        request.selected.backing.key.inode != capture.backing.key.inode) {
        return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfSemantics_t)))
        return NULL;

    TbSymbolDwarfSemantics_t *semantics = calloc(1, sizeof(*semantics));
    if (!semantics) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfSemantics_t));
        return NULL;
    }

    semantics->request                  = request;
    semantics->construction             = construction;
    semantics->coverage                 = coverage;
    semantics->view.capture              = capture;
    semantics->failure.association_index = SIZE_MAX;

    return semantics;
}


static void associations(TbSymbolDwarfSemantics_t *semantics)
{
    if (semantics->association == semantics->request.association_count) {
        start_lookup(semantics, semantics->request.selected, LOOKUP_ROOT);
        return;
    }

    TbSymbolDwarfInfoAssociation_t association = semantics->request.associations[semantics->association];
    TbSymbolDwarfSourceScope_t source;
    TbSymbolDwarfSourceScope_t info;
    semantics->failure.association_index = semantics->association;
    if (!tb_symbol_dwarf_sources_scope(semantics->request.sources, association.source_scope, &source) ||
        !tb_symbol_dwarf_sources_scope(semantics->request.sources, association.info_scope, &info) ||
        info.selection.kind != TB_SYMBOL_DWARF_INFO) {
        fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_ASSOCIATION);
        return;
    }
    if (semantics->comparing < semantics->association) {
        if (semantics->request.associations[semantics->comparing++].source_scope == association.source_scope)
            fail(semantics, TB_SYMBOL_SEMANTIC_CONFLICT, TB_SYMBOL_SEMANTIC_ASSOCIATION);
        return;
    }

    ++semantics->association;
    semantics->comparing = 0;
}


static void lookup_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_lookup_step(&semantics->lookup,
        (unsigned)max_steps);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    if (status != TB_SYMBOL_REFERENCE_FOUND) {
        semantics->failure.lookup_status = status;
        fail(semantics, reference_status(status), TB_SYMBOL_SEMANTIC_LOOKUP);
        return;
    }

    TbSymbolReferenceTarget_t record;
    (void)tb_symbol_dwarf_source_lookup_view(&semantics->lookup, &semantics->current, &record);
    semantics->failure.record = record;
    switch (semantics->purpose) {
        case LOOKUP_ROOT:
            semantics->view.selected = record;
            semantics->view.source   = semantics->current;
            if (tb_symbol_entity_init(&semantics->entity, semantics->current.tree, record.entry_index) !=
                TB_SYMBOL_ENTITY_PENDING) {
                semantics->failure.entity_status = TB_SYMBOL_ENTITY_INVALID;
                fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_ENTITY);
            } else {
                semantics->phase = SEMANTIC_ENTITY;
            }
            break;
        case LOOKUP_GRAPH_SOURCE:
            if (tb_symbol_graph_source(&semantics->graph, &semantics->current.units,
                &semantics->current.tree, semantics->current.unit_index) == TB_SYMBOL_GRAPH_INVALID) {
                semantics->failure.graph_status = TB_SYMBOL_GRAPH_INVALID;
                fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_RELATIONSHIPS);
            } else {
                semantics->phase = SEMANTIC_GRAPH;
            }
            break;
        case LOOKUP_GRAPH_TARGET:
            semantics->association = 0;
            semantics->has_info    = false;
            semantics->phase = semantics->graph_need.source.reference.kind == TB_SYMBOL_REFERENCE_INFO ?
                SEMANTIC_INFO : SEMANTIC_TARGET;
            break;
        case LOOKUP_CONTEXT:
            if (tb_symbol_context_source(&semantics->context, &semantics->current.units,
                &semantics->current.tree, semantics->current.unit_index) == TB_SYMBOL_CONTEXT_INVALID) {
                semantics->failure.context_status = TB_SYMBOL_CONTEXT_INVALID;
                fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_CONTEXT);
            } else {
                semantics->phase = SEMANTIC_CONTEXT;
            }
            break;
    }
}


static void entity_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolEntityStatus_e status = tb_symbol_entity_step(&semantics->entity, max_steps);
    if (status == TB_SYMBOL_ENTITY_PENDING)
        return;
    if (status != TB_SYMBOL_ENTITY_READY) {
        semantics->failure.entity_status = status;
        (void)tb_symbol_entity_failure(&semantics->entity, &semantics->failure.entity_field,
            &semantics->failure.entity_selection);
        fail(semantics, status == TB_SYMBOL_ENTITY_CONFLICT ? TB_SYMBOL_SEMANTIC_CONFLICT :
            status == TB_SYMBOL_ENTITY_MALFORMED ? TB_SYMBOL_SEMANTIC_MALFORMED : TB_SYMBOL_SEMANTIC_INVALID,
            TB_SYMBOL_SEMANTIC_ENTITY);
        return;
    }

    (void)tb_symbol_entity_view(&semantics->entity, &semantics->view.entity);
    (void)tb_symbol_entity_role(&semantics->entity, &semantics->view.role);
    semantics->phase = SEMANTIC_ALLOCATE;
}


static size_t minimum(size_t left, size_t right)
{
    return left < right ? left : right;
}


static bool add_array(size_t *bytes, size_t count, size_t item)
{
    if (count > (SIZE_MAX - *bytes) / item)
        return false;

    *bytes += count * item;

    return true;
}


static void allocate(TbSymbolDwarfSemantics_t *semantics)
{
    const TbSymbolDwarfSemanticLimits_t *limits = &semantics->request.limits;
    size_t nodes = minimum(limits->scope_nodes, semantics->coverage.dies);
    size_t graph = minimum(limits->relationship_nodes, semantics->coverage.dies);
    size_t edges = limits->scope_edges;
    if (graph && nodes <= SIZE_MAX / graph)
        edges = minimum(edges, nodes * graph);
    uint64_t depth = semantics->view.source.tree.max_depth;
    size_t   facts = depth < SIZE_MAX ? minimum(limits->inline_facts, (size_t)depth + 1) :
        limits->inline_facts;
    size_t   bytes = 0;
    if (!nodes || !graph || !edges || !facts) {
        fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    if (!add_array(&bytes, nodes, sizeof(*semantics->nodes)) ||
        !add_array(&bytes, nodes, sizeof(*semantics->slots)) ||
        !add_array(&bytes, edges, sizeof(*semantics->edges)) ||
        !add_array(&bytes, facts, sizeof(*semantics->facts)) ||
        !add_array(&bytes, graph, sizeof(*semantics->graph_nodes)) ||
        !add_array(&bytes, graph, sizeof(*semantics->context_anchors)) ||
        !tb_symbol_budget_reserve(semantics->construction, bytes)) {
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    semantics->array_bytes     = bytes;
    semantics->node_capacity   = nodes;
    semantics->edge_capacity   = edges;
    semantics->graph_capacity  = graph;
    semantics->inline_capacity = facts;

    semantics->nodes           = calloc(nodes, sizeof(*semantics->nodes));
    semantics->slots           = calloc(nodes, sizeof(*semantics->slots));
    semantics->edges           = calloc(edges, sizeof(*semantics->edges));
    semantics->facts           = calloc(facts, sizeof(*semantics->facts));
    semantics->graph_nodes     = calloc(graph, sizeof(*semantics->graph_nodes));
    semantics->context_anchors = calloc(graph, sizeof(*semantics->context_anchors));
    if (!semantics->nodes || !semantics->slots || !semantics->edges || !semantics->facts ||
        !semantics->graph_nodes || !semantics->context_anchors) {
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    if (tb_symbol_scope_init(&semantics->scope, semantics->view.selected, semantics->nodes, nodes,
        semantics->edges, edges) != TB_SYMBOL_SCOPE_SOURCE) {
        semantics->failure.scope_status = TB_SYMBOL_SCOPE_INVALID;
        fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_SCOPE);
        return;
    }
    semantics->phase = SEMANTIC_SCOPE;
}


static void scope_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolScopeStatus_e status = tb_symbol_scope_step(&semantics->scope, max_steps);
    if (status == TB_SYMBOL_SCOPE_PENDING)
        return;
    if (status == TB_SYMBOL_SCOPE_SOURCE) {
        semantics->phase = SEMANTIC_PROOF;
        return;
    }
    if (status == TB_SYMBOL_SCOPE_READY) {
        (void)tb_symbol_scope_view(&semantics->scope, &semantics->view.scopes);
        semantics->phase = SEMANTIC_LOCALITY_INIT;
        return;
    }

    semantics->failure.scope_status = status;
    (void)tb_symbol_scope_failure(&semantics->scope, &semantics->failure.scope);
    semantics->failure.record = semantics->failure.scope.record;
    fail(semantics, status == TB_SYMBOL_SCOPE_RESOURCE ? TB_SYMBOL_SEMANTIC_RESOURCE :
        status == TB_SYMBOL_SCOPE_DEPENDENCY ? TB_SYMBOL_SEMANTIC_DEPENDENCY :
        status == TB_SYMBOL_SCOPE_INVALID ? TB_SYMBOL_SEMANTIC_INVALID : TB_SYMBOL_SEMANTIC_CONFLICT,
        TB_SYMBOL_SEMANTIC_SCOPE);
}


static void proof(TbSymbolDwarfSemantics_t *semantics)
{
    TbSymbolScopeNeed_t need;
    (void)tb_symbol_scope_need(&semantics->scope, &need);
    semantics->failure.record = need.record;

    size_t bytes = sizeof(SemanticProof_t);
    if (!tb_symbol_budget_reserve(semantics->construction, bytes)) {
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    SemanticProof_t *candidate = calloc(1, sizeof(*candidate));
    if (!candidate) {
        (void)tb_symbol_budget_release(semantics->construction, bytes);
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    candidate->bytes  = bytes;
    candidate->next   = semantics->proofs;
    semantics->proofs = candidate;
    semantics->active = candidate;

    if (tb_symbol_graph_init(&semantics->graph, need.record, semantics->graph_nodes,
        semantics->graph_capacity) !=
        TB_SYMBOL_GRAPH_SOURCE) {
        semantics->failure.graph_status = TB_SYMBOL_GRAPH_INVALID;
        fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_RELATIONSHIPS);
        return;
    }
    semantics->phase = SEMANTIC_GRAPH;
}


static void graph_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolGraphStatus_e status = tb_symbol_graph_step(&semantics->graph, max_steps);
    if (status == TB_SYMBOL_GRAPH_PENDING)
        return;
    if (status == TB_SYMBOL_GRAPH_SOURCE || status == TB_SYMBOL_GRAPH_TARGET) {
        (void)tb_symbol_graph_need(&semantics->graph, &semantics->graph_need);
        start_lookup(semantics, semantics->graph_need.record,
            status == TB_SYMBOL_GRAPH_SOURCE ? LOOKUP_GRAPH_SOURCE : LOOKUP_GRAPH_TARGET);
        return;
    }
    if (status == TB_SYMBOL_GRAPH_READY) {
        (void)tb_symbol_graph_view(&semantics->graph, &semantics->active->graph);
        if (tb_symbol_context_init(&semantics->context, semantics->active->graph,
            semantics->context_anchors, semantics->graph_capacity) != TB_SYMBOL_CONTEXT_PENDING) {
            semantics->failure.context_status = TB_SYMBOL_CONTEXT_INVALID;
            fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_CONTEXT);
            return;
        }
        semantics->phase = SEMANTIC_CONTEXT;
        return;
    }

    semantics->failure.graph_status = status;
    (void)tb_symbol_graph_failure(&semantics->graph, &semantics->failure.graph);
    semantics->failure.record = semantics->failure.graph.record;
    TbSymbolRelationStatus_e relation = semantics->failure.graph.relation_status;
    TbSymbolDwarfSemanticStatus_e result = TB_SYMBOL_SEMANTIC_CONFLICT;
    if (status == TB_SYMBOL_GRAPH_RESOURCE)
        result = TB_SYMBOL_SEMANTIC_RESOURCE;
    else if (status == TB_SYMBOL_GRAPH_DEPENDENCY || relation == TB_SYMBOL_RELATION_DEPENDENCY ||
             relation == TB_SYMBOL_RELATION_RANGE || relation == TB_SYMBOL_RELATION_MISSING_TARGET)
        result = TB_SYMBOL_SEMANTIC_DEPENDENCY;
    else if (relation == TB_SYMBOL_RELATION_UNSUPPORTED)
        result = TB_SYMBOL_SEMANTIC_UNSUPPORTED;
    else if (relation == TB_SYMBOL_RELATION_MALFORMED)
        result = TB_SYMBOL_SEMANTIC_MALFORMED;
    else if (status == TB_SYMBOL_GRAPH_INVALID || relation == TB_SYMBOL_RELATION_INVALID)
        result = TB_SYMBOL_SEMANTIC_INVALID;
    fail(semantics, result, TB_SYMBOL_SEMANTIC_RELATIONSHIPS);
}


static void context_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolContextStatus_e status = tb_symbol_context_step(&semantics->context, max_steps);
    if (status == TB_SYMBOL_CONTEXT_PENDING)
        return;
    if (status == TB_SYMBOL_CONTEXT_SOURCE) {
        TbSymbolGraphNeed_t need;
        (void)tb_symbol_context_need(&semantics->context, &need);
        start_lookup(semantics, need.record, LOOKUP_CONTEXT);
        return;
    }
    if (status == TB_SYMBOL_CONTEXT_READY) {
        (void)tb_symbol_context_view(&semantics->context, &semantics->active->contexts);
        semantics->phase = SEMANTIC_RETAIN;
        return;
    }

    semantics->failure.context_status = status;
    (void)tb_symbol_context_failure(&semantics->context, &semantics->failure.context);
    semantics->failure.record = semantics->failure.context.record;
    fail(semantics, status == TB_SYMBOL_CONTEXT_RESOURCE ? TB_SYMBOL_SEMANTIC_RESOURCE :
        status == TB_SYMBOL_CONTEXT_DEPENDENCY ? TB_SYMBOL_SEMANTIC_DEPENDENCY : TB_SYMBOL_SEMANTIC_INVALID,
        TB_SYMBOL_SEMANTIC_CONTEXT);
}


static void retain_proof(TbSymbolDwarfSemantics_t *semantics)
{
    SemanticProof_t *proof   = semantics->active;
    size_t          nodes   = proof->graph.count;
    size_t          anchors = proof->contexts.count;
    size_t          bytes   = 0;
    if (!nodes || nodes > semantics->graph_capacity || !anchors || anchors > nodes ||
        !add_array(&bytes, nodes, sizeof(*proof->nodes)) ||
        !add_array(&bytes, anchors, sizeof(*proof->anchors)) || bytes > SIZE_MAX - proof->bytes ||
        !tb_symbol_budget_reserve(semantics->construction, bytes)) {
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    proof->bytes  += bytes;
    proof->nodes   = calloc(nodes, sizeof(*proof->nodes));
    proof->anchors = calloc(anchors, sizeof(*proof->anchors));
    if (!proof->nodes || !proof->anchors) {
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_ALLOCATION);
        return;
    }

    semantics->copied_nodes   = 0;
    semantics->copied_anchors = 0;
    semantics->phase          = SEMANTIC_COPY;
}


static void copy_proof(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    SemanticProof_t *proof = semantics->active;
    size_t          bytes = 0;

    for (size_t step = 0; step < max_steps; ++step) {
        if (semantics->copied_nodes < proof->graph.count) {
            if (sizeof(*proof->nodes) > 65536 - bytes)
                return;

            size_t index = semantics->copied_nodes++;
            proof->nodes[index] = semantics->graph_nodes[index];
            bytes += sizeof(*proof->nodes);
        } else if (semantics->copied_anchors < proof->contexts.count) {
            if (sizeof(*proof->anchors) > 65536 - bytes)
                return;

            size_t index = semantics->copied_anchors++;
            proof->anchors[index] = semantics->context_anchors[index];
            bytes += sizeof(*proof->anchors);
        } else {
            /* Scope borrowers retain compact proofs; only scratch storage is reused. */
            proof->graph.nodes      = proof->nodes;
            proof->contexts.anchors = proof->anchors;
            if (tb_symbol_scope_source(&semantics->scope, &proof->graph, &proof->contexts) ==
                TB_SYMBOL_SCOPE_INVALID) {
                semantics->failure.scope_status = TB_SYMBOL_SCOPE_INVALID;
                fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_SCOPE);
                return;
            }
            semantics->phase = SEMANTIC_SCOPE;
            return;
        }
    }
}


static void find_info(TbSymbolDwarfSemantics_t *semantics)
{
    if (semantics->association == semantics->request.association_count) {
        semantics->phase = SEMANTIC_TARGET;
        return;
    }

    size_t index = semantics->association++;
    TbSymbolDwarfInfoAssociation_t association = semantics->request.associations[index];
    if (association.source_scope != semantics->current.scope_index)
        return;

    (void)tb_symbol_dwarf_sources_scope(semantics->request.sources, association.info_scope, &semantics->info);
    if (semantics->info.availability != TB_SYMBOL_SOURCE_AVAILABLE) {
        semantics->failure.association_index = index;
        fail(semantics, TB_SYMBOL_SEMANTIC_UNSUPPORTED, TB_SYMBOL_SEMANTIC_ASSOCIATION);
        return;
    }
    semantics->has_info = true;
    semantics->phase = SEMANTIC_TARGET;
}


static void target(TbSymbolDwarfSemantics_t *semantics)
{
    const TbSymbolUnitsView_t *info = semantics->has_info ? &semantics->info.units : NULL;
    TbSymbolRelationNeed_t need;
    TbSymbolRelationStatus_e status = tb_symbol_relation_need(semantics->graph_need.source, info, &need);
    if (status != TB_SYMBOL_RELATION_READY) {
        if (tb_symbol_graph_target(&semantics->graph, info, NULL) == TB_SYMBOL_GRAPH_INVALID) {
            semantics->failure.graph_status = TB_SYMBOL_GRAPH_INVALID;
            fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_RELATIONSHIPS);
            return;
        }
        semantics->phase = SEMANTIC_GRAPH;
        return;
    }

    TbSymbolDwarfSourceScope_t scope;
    if (semantics->has_info) {
        scope = semantics->info;
    } else {
        (void)tb_symbol_dwarf_sources_scope(semantics->request.sources, semantics->current.scope_index,
            &scope);
    }
    TbSymbolDwarfSourceView_t unit;
    if (need.target.unit_index >= scope.unit_count ||
        !tb_symbol_dwarf_sources_unit(semantics->request.sources,
            scope.first_unit + (size_t)need.target.unit_index, &unit) ||
        unit.units.entries[unit.unit_index].offset != need.target.unit_offset) {
        fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_RELATIONSHIPS);
        return;
    }
    if (unit.availability != TB_SYMBOL_SOURCE_AVAILABLE) {
        semantics->failure.record = (TbSymbolReferenceTarget_t) {
            .backing       = need.target.backing,
            .section_index = need.target.section_index,
            .unit_offset   = need.target.unit_offset,
            .record_offset = need.target.record_offset
        };
        semantics->failure.lookup_status = unit.availability == TB_SYMBOL_SOURCE_DEPENDENCY ?
            TB_SYMBOL_REFERENCE_DEPENDENCY : TB_SYMBOL_REFERENCE_UNSUPPORTED;
        fail(semantics, reference_status(semantics->failure.lookup_status), TB_SYMBOL_SEMANTIC_LOOKUP);
        return;
    }

    if (tb_symbol_graph_target(&semantics->graph, info, &unit.tree) == TB_SYMBOL_GRAPH_INVALID) {
        semantics->failure.graph_status = TB_SYMBOL_GRAPH_INVALID;
        fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_RELATIONSHIPS);
        return;
    }
    semantics->phase = SEMANTIC_GRAPH;
}


static void locality_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolLocalityStatus_e status = tb_symbol_locality_step(&semantics->locality, max_steps);
    if (status == TB_SYMBOL_LOCALITY_PENDING)
        return;
    if (status == TB_SYMBOL_LOCALITY_READY) {
        (void)tb_symbol_locality_view(&semantics->locality, &semantics->view.locality);
        semantics->phase = SEMANTIC_INLINE_INIT;
        return;
    }

    semantics->failure.locality_status = status;
    (void)tb_symbol_locality_failure(&semantics->locality, &semantics->failure.locality);
    semantics->failure.record = semantics->failure.locality.record;
    fail(semantics, status == TB_SYMBOL_LOCALITY_RESOURCE ? TB_SYMBOL_SEMANTIC_RESOURCE :
        status == TB_SYMBOL_LOCALITY_UNSUPPORTED ? TB_SYMBOL_SEMANTIC_UNSUPPORTED :
        status == TB_SYMBOL_LOCALITY_INVALID ? TB_SYMBOL_SEMANTIC_INVALID : TB_SYMBOL_SEMANTIC_CONFLICT,
        TB_SYMBOL_SEMANTIC_LOCALITY);
}


static void inline_step(TbSymbolDwarfSemantics_t *semantics, size_t max_steps)
{
    TbSymbolInlineScopeStatus_e status;
    if (semantics->inline_scope.status == TB_SYMBOL_INLINE_SCOPE_SCHEMA) {
        TbSymbolAbbrevView_t schema;
        (void)tb_symbol_abbrev_view(semantics->view.source.abbrev, &schema);
        status = tb_symbol_inline_scope_schema(&semantics->inline_scope, &schema);
    } else {
        status = tb_symbol_inline_scope_step(&semantics->inline_scope, max_steps);
    }
    if (status == TB_SYMBOL_INLINE_SCOPE_PENDING || status == TB_SYMBOL_INLINE_SCOPE_SCHEMA)
        return;
    if (status == TB_SYMBOL_INLINE_SCOPE_READY) {
        (void)tb_symbol_inline_scope_view(&semantics->inline_scope, &semantics->view.inline_scope);
        semantics->status = TB_SYMBOL_SEMANTIC_READY;
        return;
    }

    semantics->failure.inline_status = status;
    (void)tb_symbol_inline_scope_failure(&semantics->inline_scope, &semantics->failure.inline_scope);
    semantics->failure.record = semantics->failure.inline_scope.record;
    fail(semantics, status == TB_SYMBOL_INLINE_SCOPE_RESOURCE ? TB_SYMBOL_SEMANTIC_RESOURCE :
        status == TB_SYMBOL_INLINE_SCOPE_DEPENDENCY ? TB_SYMBOL_SEMANTIC_DEPENDENCY :
        status == TB_SYMBOL_INLINE_SCOPE_UNSUPPORTED ? TB_SYMBOL_SEMANTIC_UNSUPPORTED :
        status == TB_SYMBOL_INLINE_SCOPE_MALFORMED ? TB_SYMBOL_SEMANTIC_MALFORMED :
        status == TB_SYMBOL_INLINE_SCOPE_INVALID ? TB_SYMBOL_SEMANTIC_INVALID : TB_SYMBOL_SEMANTIC_CONFLICT,
        TB_SYMBOL_SEMANTIC_INLINE);
}


TbSymbolDwarfSemanticStatus_e tb_symbol_dwarf_semantics_step(TbSymbolDwarfSemantics_t *semantics,
    size_t max_steps)
{
    if (!semantics || !max_steps || max_steps > 256)
        return TB_SYMBOL_SEMANTIC_INVALID;
    if (semantics->retiring)
        return TB_SYMBOL_SEMANTIC_CANCELLED;
    if (!tb_symbol_dwarf_sources_ready(semantics->request.sources)) {
        fail(semantics, TB_SYMBOL_SEMANTIC_DEPENDENCY, TB_SYMBOL_SEMANTIC_LOOKUP);
        return semantics->status;
    }
    if (semantics->status != TB_SYMBOL_SEMANTIC_PENDING)
        return semantics->status;

    switch (semantics->phase) {
        case SEMANTIC_ASSOCIATIONS: associations(semantics); break;
        case SEMANTIC_LOOKUP:       lookup_step(semantics, max_steps); break;
        case SEMANTIC_ENTITY:       entity_step(semantics, max_steps); break;
        case SEMANTIC_ALLOCATE:     allocate(semantics); break;
        case SEMANTIC_SCOPE:        scope_step(semantics, max_steps); break;
        case SEMANTIC_PROOF:        proof(semantics); break;
        case SEMANTIC_GRAPH:        graph_step(semantics, max_steps); break;
        case SEMANTIC_CONTEXT:      context_step(semantics, max_steps); break;
        case SEMANTIC_RETAIN:       retain_proof(semantics); break;
        case SEMANTIC_COPY:         copy_proof(semantics, max_steps); break;
        case SEMANTIC_INFO:         find_info(semantics); break;
        case SEMANTIC_TARGET:       target(semantics); break;
        case SEMANTIC_LOCALITY_INIT:
            if (tb_symbol_locality_init(&semantics->locality, semantics->view.scopes,
                semantics->slots, semantics->node_capacity) != TB_SYMBOL_LOCALITY_PENDING) {
                semantics->failure.locality_status = TB_SYMBOL_LOCALITY_INVALID;
                fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_LOCALITY);
            } else {
                semantics->phase = SEMANTIC_LOCALITY;
            }
            break;
        case SEMANTIC_LOCALITY: locality_step(semantics, max_steps); break;
        case SEMANTIC_INLINE_INIT:
            if (tb_symbol_inline_scope_init(&semantics->inline_scope, semantics->view.source.units,
                semantics->view.source.tree, semantics->view.source.unit_index,
                semantics->view.selected.entry_index, semantics->facts, semantics->inline_capacity) !=
                TB_SYMBOL_INLINE_SCOPE_PENDING) {
                semantics->failure.inline_status = TB_SYMBOL_INLINE_SCOPE_INVALID;
                fail(semantics, TB_SYMBOL_SEMANTIC_INVALID, TB_SYMBOL_SEMANTIC_INLINE);
            } else {
                semantics->phase = SEMANTIC_INLINE;
            }
            break;
        case SEMANTIC_INLINE: inline_step(semantics, max_steps); break;
    }

    if (semantics->progress == UINT64_MAX)
        fail(semantics, TB_SYMBOL_SEMANTIC_RESOURCE, TB_SYMBOL_SEMANTIC_PROGRESS);
    else
        ++semantics->progress;

    return semantics->status;
}


bool tb_symbol_dwarf_semantics_view(const TbSymbolDwarfSemantics_t *semantics,
    TbSymbolDwarfSemanticView_t *view)
{
    if (!semantics || semantics->retiring || !view || semantics->status != TB_SYMBOL_SEMANTIC_READY ||
        !tb_symbol_dwarf_sources_ready(semantics->request.sources)) {
        return false;
    }

    *view = semantics->view;

    return true;
}


TbSymbolDwarfSemanticFailure_t tb_symbol_dwarf_semantics_failure(const TbSymbolDwarfSemantics_t *semantics)
{
    return semantics ? semantics->failure : (TbSymbolDwarfSemanticFailure_t) {0};
}


bool tb_symbol_dwarf_semantics_cancel(TbSymbolDwarfSemantics_t *semantics)
{
    if (!semantics || semantics->retiring || semantics->status != TB_SYMBOL_SEMANTIC_PENDING)
        return false;

    semantics->status = TB_SYMBOL_SEMANTIC_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_semantics_progress(const TbSymbolDwarfSemantics_t *semantics)
{
    return semantics ? semantics->progress : 0;
}


bool tb_symbol_dwarf_semantics_discard(TbSymbolDwarfSemantics_t *semantics)
{
    if (!semantics)
        return true;

    if (!semantics->retiring) {
        semantics->retiring = true;
        free(semantics->nodes);
        free(semantics->edges);
        free(semantics->slots);
        free(semantics->facts);
        free(semantics->graph_nodes);
        free(semantics->context_anchors);
        (void)tb_symbol_budget_release(semantics->construction, semantics->array_bytes);
        return false;
    }
    if (semantics->proofs) {
        SemanticProof_t *retired = semantics->proofs;
        semantics->proofs = retired->next;
        size_t bytes = retired->bytes;
        free(retired->nodes);
        free(retired->anchors);
        free(retired);
        (void)tb_symbol_budget_release(semantics->construction, bytes);
        return false;
    }

    TbSymbolBudget_t *construction = semantics->construction;
    free(semantics);
    (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfSemantics_t));

    return true;
}
