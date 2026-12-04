#include "symbol/dwarf_parameters.h"

#include <stdlib.h>

typedef struct {
    TbSymbolDwarfSourceView_t source;
    TbSymbolReferenceTarget_t record;
    TbSymbolParameter_t      *arena;
    size_t                   count;
    size_t                   first;
} ParameterScope_t;

typedef struct {
    TbSymbolDwarfSemantics_t *owner;
} ParameterGraph_t;

typedef enum {
    PARAMETERS_ALLOCATE,
    PARAMETERS_LOOKUP,
    PARAMETERS_COUNT,
    PARAMETERS_INVENTORY,
    PARAMETERS_GRAPH_ARRAY,
    PARAMETERS_GRAPH,
    PARAMETERS_GRAPH_STEP,
    PARAMETERS_LINK_ARRAYS,
    PARAMETERS_LINKS,
    PARAMETERS_SOURCE,
    PARAMETERS_SOURCE_LOOKUP
} ParametersPhase_e;

struct tb_symbol_dwarf_parameters {
    TbSymbolDwarfParametersRequest_t request;
    TbSymbolBudget_t               *construction;
    TbSymbolDwarfParametersView_t   view;
    TbSymbolDwarfParametersFailure_t failure;
    TbSymbolGraphView_t             callables;
    ParameterScope_t              *scopes;
    TbSymbolParametersView_t       *inventories;
    ParameterGraph_t              *graphs;
    TbSymbolParameterLinkFact_t    *facts;
    TbSymbolParameterLink_t        *links;
    TbSymbolParameterSourceSlot_t  *slots;
    bool                          *reachable;
    TbSymbolParameters_t           inventory;
    TbSymbolParameterLinks_t        correspondence;
    TbSymbolParameterSource_t       selection;
    TbSymbolDwarfSourceLookup_t     lookup;
    size_t                         scope;
    size_t                         parameter;
    size_t                         total;
    size_t                         candidates;
    size_t                         allocation;
    size_t                         retiring_graph;
    size_t                         retiring_scope;
    uint64_t                       cursor;
    uint64_t                       progress;
    ParametersPhase_e              phase;
    TbSymbolDwarfParametersStatus_e status;
    bool                           retiring;
};

static bool same_capture(TbSymbolArtifactCapture_t left, TbSymbolArtifactCapture_t right)
{
    return left.context == right.context && left.revision == right.revision &&
        left.content == right.content && left.content_revision == right.content_revision &&
        left.slot == right.slot && left.backing.bytes == right.backing.bytes &&
        left.backing.key.device == right.backing.key.device &&
        left.backing.key.inode == right.backing.key.inode;
}


static bool dependencies(const TbSymbolDwarfParameters_t *parameters)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;

    return tb_symbol_dwarf_sources_capture(parameters->request.sources, &capture) &&
        tb_symbol_dwarf_semantics_view(parameters->request.semantics, &semantic) &&
        same_capture(capture, parameters->view.capture) && same_capture(capture, semantic.capture);
}


static void fail(TbSymbolDwarfParameters_t *parameters, TbSymbolDwarfParametersStatus_e status,
    TbSymbolDwarfParametersStage_e stage)
{
    parameters->status            = status;
    parameters->failure.stage     = stage;
    parameters->failure.scope     = parameters->scope;
    parameters->failure.parameter = parameters->parameter;
}


static void *allocate(TbSymbolDwarfParameters_t *parameters, size_t count, size_t stride)
{
    /* Child primitives require nonnull arenas even for an empty inventory. */
    if (!count)
        count = 1;
    if (!stride || count > SIZE_MAX / stride ||
        count * stride > SIZE_MAX - sizeof(*parameters) - parameters->allocation) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_RESOURCE, TB_SYMBOL_DWARF_PARAMETERS_ALLOCATION);
        return NULL;
    }
    size_t bytes = count * stride;
    if (!tb_symbol_budget_reserve(parameters->construction, bytes)) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_RESOURCE, TB_SYMBOL_DWARF_PARAMETERS_ALLOCATION);
        return NULL;
    }

    void *memory = calloc(count, stride);
    if (!memory) {
        (void)tb_symbol_budget_release(parameters->construction, bytes);
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_RESOURCE, TB_SYMBOL_DWARF_PARAMETERS_ALLOCATION);
        return NULL;
    }
    parameters->allocation += bytes;

    return memory;
}


TbSymbolDwarfParameters_t *tb_symbol_dwarf_parameters_create(TbSymbolDwarfParametersRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;
    if (!construction || !request.parameters || !request.relationship_records ||
        !request.limits.scope_nodes || !request.limits.scope_edges ||
        !request.limits.relationship_nodes || !request.limits.inline_facts ||
        (request.association_count && !request.associations) ||
        request.association_count > SIZE_MAX / sizeof(*request.associations) ||
        !tb_symbol_dwarf_sources_capture(request.sources, &capture) ||
        !tb_symbol_dwarf_semantics_view(request.semantics, &semantic) ||
        !same_capture(capture, semantic.capture) || !semantic.scopes.node_count ||
        (semantic.entity.tag != 0x2e && semantic.entity.tag != 0x1d)) {
        return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfParameters_t)))
        return NULL;

    TbSymbolDwarfParameters_t *parameters = calloc(1, sizeof(*parameters));
    if (!parameters) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfParameters_t));
        return NULL;
    }

    parameters->request      = request;
    parameters->construction = construction;
    parameters->callables    = semantic.scopes.nodes[0].relationships;
    parameters->view.capture  = capture;
    parameters->view.selected = semantic.selected;

    return parameters;
}


static void start_lookup(TbSymbolDwarfParameters_t *parameters, TbSymbolReferenceTarget_t record,
    ParametersPhase_e phase)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_record_init(&parameters->lookup,
        parameters->request.sources, record);
    if (status != TB_SYMBOL_REFERENCE_PENDING) {
        parameters->failure.lookup = status;
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_LOOKUP);
        return;
    }
    parameters->phase = phase;
}


static void allocate_scopes(TbSymbolDwarfParameters_t *parameters)
{
    size_t count = parameters->callables.count;
    if (!count) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_INVENTORY);
        return;
    }
    parameters->scopes = allocate(parameters, count, sizeof(*parameters->scopes));
    if (!parameters->scopes)
        return;
    parameters->inventories = allocate(parameters, count, sizeof(*parameters->inventories));
    if (!parameters->inventories)
        return;

    start_lookup(parameters, parameters->callables.nodes[0].record, PARAMETERS_LOOKUP);
}


static void lookup(TbSymbolDwarfParameters_t *parameters, size_t max_steps)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_lookup_step(&parameters->lookup,
        (unsigned)max_steps);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    TbSymbolDwarfSourceView_t source;
    TbSymbolReferenceTarget_t record;
    if (status != TB_SYMBOL_REFERENCE_FOUND ||
        !tb_symbol_dwarf_source_lookup_view(&parameters->lookup, &source, &record)) {
        parameters->failure.lookup = status;
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY, TB_SYMBOL_DWARF_PARAMETERS_LOOKUP);
        return;
    }

    if (parameters->phase == PARAMETERS_SOURCE_LOOKUP) {
        TbSymbolParameterSourceStatus_e supplied = tb_symbol_parameter_source_source(&parameters->selection,
            &source.units, &source.tree, source.unit_index);
        if (supplied != TB_SYMBOL_PARAMETER_SOURCE_PENDING) {
            fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_SELECTION);
            return;
        }
        parameters->phase = PARAMETERS_SOURCE;
        return;
    }

    ParameterScope_t *scope = &parameters->scopes[parameters->scope];
    scope->source = source;
    scope->record = record;
    scope->first  = parameters->total;
    parameters->cursor = record.entry_index + 1;
    parameters->phase  = PARAMETERS_COUNT;
}


static void count_inventory(TbSymbolDwarfParameters_t *parameters, size_t max_steps)
{
    ParameterScope_t *scope = &parameters->scopes[parameters->scope];
    for (size_t step = 0; step < max_steps; ++step) {
        if (parameters->cursor == scope->source.tree.count ||
            scope->source.tree.entries[parameters->cursor].parent < scope->record.entry_index) {
            scope->arena = allocate(parameters, scope->count, sizeof(*scope->arena));
            if (!scope->arena)
                return;
            if (tb_symbol_parameters_init(&parameters->inventory, scope->source.tree,
                    scope->record.entry_index, scope->arena, scope->count) != TB_SYMBOL_PARAMETERS_PENDING) {
                fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_INVENTORY);
                return;
            }
            parameters->phase = PARAMETERS_INVENTORY;
            return;
        }
        const TbSymbolDieEntry_t *entry = &scope->source.tree.entries[parameters->cursor++];
        if (entry->parent == scope->record.entry_index && (entry->tag == 0x05 || entry->tag == 0x18)) {
            if (parameters->total == parameters->request.parameters) {
                fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_RESOURCE, TB_SYMBOL_DWARF_PARAMETERS_INVENTORY);
                return;
            }
            ++scope->count;
            ++parameters->total;
        }
    }
}


static void inventory(TbSymbolDwarfParameters_t *parameters, size_t max_steps)
{
    TbSymbolParametersStatus_e status = tb_symbol_parameters_step(&parameters->inventory, max_steps);
    if (status == TB_SYMBOL_PARAMETERS_PENDING)
        return;
    if (status != TB_SYMBOL_PARAMETERS_READY) {
        (void)tb_symbol_parameters_failure(&parameters->inventory, &parameters->failure.inventory);
        TbSymbolDwarfParametersStatus_e outcome = TB_SYMBOL_DWARF_PARAMETERS_INVALID;
        if (status == TB_SYMBOL_PARAMETERS_RESOURCE)
            outcome = TB_SYMBOL_DWARF_PARAMETERS_RESOURCE;
        else if (status == TB_SYMBOL_PARAMETERS_CONFLICT)
            outcome = TB_SYMBOL_DWARF_PARAMETERS_CONFLICT;
        else if (status == TB_SYMBOL_PARAMETERS_MALFORMED)
            outcome = TB_SYMBOL_DWARF_PARAMETERS_MALFORMED;
        fail(parameters, outcome, TB_SYMBOL_DWARF_PARAMETERS_INVENTORY);
        return;
    }
    if (!tb_symbol_parameters_view(&parameters->inventory, &parameters->inventories[parameters->scope]) ||
        parameters->inventories[parameters->scope].count != parameters->scopes[parameters->scope].count) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_INVENTORY);
        return;
    }

    if (++parameters->scope == parameters->callables.count) {
        parameters->scope = 0;
        parameters->phase = PARAMETERS_GRAPH_ARRAY;
    } else {
        start_lookup(parameters, parameters->callables.nodes[parameters->scope].record, PARAMETERS_LOOKUP);
    }
}


static void next_parameter(TbSymbolDwarfParameters_t *parameters)
{
    ++parameters->parameter;
    parameters->phase = PARAMETERS_GRAPH;
}


static void begin_graph(TbSymbolDwarfParameters_t *parameters)
{
    if (parameters->scope == parameters->callables.count) {
        parameters->phase = PARAMETERS_LINK_ARRAYS;
        return;
    }
    ParameterScope_t *scope = &parameters->scopes[parameters->scope];
    if (parameters->parameter == scope->count) {
        ++parameters->scope;
        parameters->parameter = 0;
        return;
    }
    const TbSymbolParameter_t *parameter = &scope->arena[parameters->parameter];
    if (parameter->unspecified) {
        next_parameter(parameters);
        return;
    }

    TbSymbolDwarfSemanticsRequest_t request = {
        .sources           = parameters->request.sources,
        .selected          = parameter->record,
        .associations      = parameters->request.associations,
        .association_count = parameters->request.association_count,
        .limits            = parameters->request.limits
    };
    size_t index = scope->first + parameters->parameter;
    parameters->graphs[index].owner = tb_symbol_dwarf_semantics_create(request, parameters->construction);
    if (!parameters->graphs[index].owner) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_RESOURCE, TB_SYMBOL_DWARF_PARAMETERS_ALLOCATION);
        return;
    }
    parameters->phase = PARAMETERS_GRAPH_STEP;
}


static void graph(TbSymbolDwarfParameters_t *parameters, size_t max_steps)
{
    size_t index = parameters->scopes[parameters->scope].first + parameters->parameter;
    TbSymbolDwarfSemantics_t *child = parameters->graphs[index].owner;
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(child, max_steps);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status != TB_SYMBOL_SEMANTIC_READY) {
        parameters->failure.relationships = tb_symbol_dwarf_semantics_failure(child);
        TbSymbolDwarfParametersStatus_e outcome = TB_SYMBOL_DWARF_PARAMETERS_INVALID;
        switch (status) {
        case TB_SYMBOL_SEMANTIC_DEPENDENCY: outcome = TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY; break;
        case TB_SYMBOL_SEMANTIC_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_PARAMETERS_UNSUPPORTED; break;
        case TB_SYMBOL_SEMANTIC_CONFLICT: outcome = TB_SYMBOL_DWARF_PARAMETERS_CONFLICT; break;
        case TB_SYMBOL_SEMANTIC_MALFORMED: outcome = TB_SYMBOL_DWARF_PARAMETERS_MALFORMED; break;
        case TB_SYMBOL_SEMANTIC_RESOURCE: outcome = TB_SYMBOL_DWARF_PARAMETERS_RESOURCE; break;
        default: break;
        }
        fail(parameters, outcome, TB_SYMBOL_DWARF_PARAMETERS_RELATIONSHIPS);
        return;
    }
    TbSymbolDwarfSemanticView_t semantic;
    if (!tb_symbol_dwarf_semantics_view(child, &semantic) || !semantic.scopes.node_count) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_RELATIONSHIPS);
        return;
    }
    size_t count = semantic.scopes.nodes[0].relationships.count;
    if (count > parameters->request.relationship_records - parameters->candidates) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_RESOURCE, TB_SYMBOL_DWARF_PARAMETERS_CORRESPONDENCE);
        return;
    }
    parameters->candidates += count;
    next_parameter(parameters);
}


static void allocate_links(TbSymbolDwarfParameters_t *parameters)
{
    parameters->facts = allocate(parameters, parameters->total, sizeof(*parameters->facts));
    if (!parameters->facts)
        return;
    parameters->links = allocate(parameters, parameters->candidates, sizeof(*parameters->links));
    if (!parameters->links)
        return;
    parameters->reachable = allocate(parameters, parameters->callables.count, sizeof(*parameters->reachable));
    if (!parameters->reachable)
        return;
    parameters->slots = allocate(parameters, parameters->callables.count, sizeof(*parameters->slots));
    if (!parameters->slots)
        return;

    if (tb_symbol_parameter_links_init(&parameters->correspondence, parameters->callables,
            parameters->inventories, parameters->callables.count, parameters->facts, parameters->total,
            parameters->links, parameters->candidates, parameters->reachable, parameters->callables.count) !=
        TB_SYMBOL_PARAMETER_LINKS_PENDING) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_CORRESPONDENCE);
        return;
    }
    parameters->phase = PARAMETERS_LINKS;
}


static void correspondence(TbSymbolDwarfParameters_t *parameters, size_t max_steps)
{
    TbSymbolParameterLinksStatus_e status = tb_symbol_parameter_links_step(&parameters->correspondence,
        max_steps);
    if (status == TB_SYMBOL_PARAMETER_LINKS_PENDING)
        return;
    if (status == TB_SYMBOL_PARAMETER_LINKS_GRAPH) {
        size_t scope;
        size_t parameter;
        TbSymbolReferenceTarget_t record;
        TbSymbolDwarfSemanticView_t semantic;
        if (!tb_symbol_parameter_links_need(&parameters->correspondence, &scope, &parameter, &record) ||
            scope >= parameters->callables.count || parameter >= parameters->scopes[scope].count ||
            !tb_symbol_dwarf_semantics_view(
                parameters->graphs[parameters->scopes[scope].first + parameter].owner,
                &semantic) || !semantic.scopes.node_count ||
            tb_symbol_parameter_links_graph(&parameters->correspondence,
                &semantic.scopes.nodes[0].relationships) != TB_SYMBOL_PARAMETER_LINKS_PENDING) {
            fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_CORRESPONDENCE);
        }
        return;
    }
    if (status != TB_SYMBOL_PARAMETER_LINKS_READY) {
        (void)tb_symbol_parameter_links_failure(&parameters->correspondence,
            &parameters->failure.correspondence);
        TbSymbolDwarfParametersStatus_e outcome = status == TB_SYMBOL_PARAMETER_LINKS_CONFLICT ?
            TB_SYMBOL_DWARF_PARAMETERS_CONFLICT : status == TB_SYMBOL_PARAMETER_LINKS_DEPENDENCY ?
            TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY : status == TB_SYMBOL_PARAMETER_LINKS_RESOURCE ?
            TB_SYMBOL_DWARF_PARAMETERS_RESOURCE : TB_SYMBOL_DWARF_PARAMETERS_INVALID;
        fail(parameters, outcome, TB_SYMBOL_DWARF_PARAMETERS_CORRESPONDENCE);
        return;
    }

    TbSymbolParameterLinksView_t view;
    if (!tb_symbol_parameter_links_view(&parameters->correspondence, &view) ||
        tb_symbol_parameter_source_init(&parameters->selection, view, parameters->slots,
            parameters->callables.count) != TB_SYMBOL_PARAMETER_SOURCE_PENDING) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_SELECTION);
        return;
    }
    parameters->phase = PARAMETERS_SOURCE;
}


static void select_source(TbSymbolDwarfParameters_t *parameters, size_t max_steps)
{
    TbSymbolParameterSourceStatus_e status =
        tb_symbol_parameter_source_step(&parameters->selection, max_steps);
    if (status == TB_SYMBOL_PARAMETER_SOURCE_PENDING)
        return;
    if (status == TB_SYMBOL_PARAMETER_SOURCE_SOURCE) {
        TbSymbolGraphNeed_t need;
        if (!tb_symbol_parameter_source_need(&parameters->selection, &need)) {
            fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_SELECTION);
            return;
        }
        start_lookup(parameters, need.record, PARAMETERS_SOURCE_LOOKUP);
        return;
    }
    if (status == TB_SYMBOL_PARAMETER_SOURCE_READY || status == TB_SYMBOL_PARAMETER_SOURCE_PARTIAL) {
        if (!tb_symbol_parameter_source_view(&parameters->selection, &parameters->view.source)) {
            fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_SELECTION);
            return;
        }
        parameters->status = status == TB_SYMBOL_PARAMETER_SOURCE_READY ?
            TB_SYMBOL_DWARF_PARAMETERS_READY : TB_SYMBOL_DWARF_PARAMETERS_PARTIAL;
        return;
    }

    (void)tb_symbol_parameter_source_failure(&parameters->selection, &parameters->failure.selection);
    TbSymbolDwarfParametersStatus_e outcome = TB_SYMBOL_DWARF_PARAMETERS_INVALID;
    if (status == TB_SYMBOL_PARAMETER_SOURCE_CONFLICT)
        outcome = TB_SYMBOL_DWARF_PARAMETERS_CONFLICT;
    else if (status == TB_SYMBOL_PARAMETER_SOURCE_MALFORMED)
        outcome = TB_SYMBOL_DWARF_PARAMETERS_MALFORMED;
    else if (status == TB_SYMBOL_PARAMETER_SOURCE_DEPENDENCY)
        outcome = TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY;
    else if (status == TB_SYMBOL_PARAMETER_SOURCE_RESOURCE)
        outcome = TB_SYMBOL_DWARF_PARAMETERS_RESOURCE;
    fail(parameters, outcome, TB_SYMBOL_DWARF_PARAMETERS_SELECTION);
}


TbSymbolDwarfParametersStatus_e tb_symbol_dwarf_parameters_step(TbSymbolDwarfParameters_t *parameters,
    size_t max_steps)
{
    if (!parameters || !max_steps || max_steps > 256 || parameters->retiring)
        return TB_SYMBOL_DWARF_PARAMETERS_INVALID;
    if (!dependencies(parameters)) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY, TB_SYMBOL_DWARF_PARAMETERS_LOOKUP);
        return parameters->status;
    }
    if (parameters->status != TB_SYMBOL_DWARF_PARAMETERS_PENDING)
        return parameters->status;
    if (parameters->progress == UINT64_MAX) {
        fail(parameters, TB_SYMBOL_DWARF_PARAMETERS_INVALID, TB_SYMBOL_DWARF_PARAMETERS_PROGRESS);
        return parameters->status;
    }

    switch (parameters->phase) {
    case PARAMETERS_ALLOCATE: allocate_scopes(parameters); break;
    case PARAMETERS_LOOKUP:
    case PARAMETERS_SOURCE_LOOKUP: lookup(parameters, max_steps); break;
    case PARAMETERS_COUNT: count_inventory(parameters, max_steps); break;
    case PARAMETERS_INVENTORY: inventory(parameters, max_steps); break;
    case PARAMETERS_GRAPH_ARRAY:
        parameters->graphs = allocate(parameters, parameters->total, sizeof(*parameters->graphs));
        if (parameters->graphs)
            parameters->phase = PARAMETERS_GRAPH;
        break;
    case PARAMETERS_GRAPH: begin_graph(parameters); break;
    case PARAMETERS_GRAPH_STEP: graph(parameters, max_steps); break;
    case PARAMETERS_LINK_ARRAYS: allocate_links(parameters); break;
    case PARAMETERS_LINKS: correspondence(parameters, max_steps); break;
    case PARAMETERS_SOURCE: select_source(parameters, max_steps); break;
    }
    ++parameters->progress;

    return parameters->status;
}


bool tb_symbol_dwarf_parameters_view(const TbSymbolDwarfParameters_t *parameters,
    TbSymbolDwarfParametersView_t *view)
{
    if (!parameters || !view || parameters->retiring ||
        (parameters->status != TB_SYMBOL_DWARF_PARAMETERS_READY &&
         parameters->status != TB_SYMBOL_DWARF_PARAMETERS_PARTIAL) || !dependencies(parameters)) {
        return false;
    }
    *view = parameters->view;

    return true;
}


TbSymbolDwarfParametersFailure_t tb_symbol_dwarf_parameters_failure(
    const TbSymbolDwarfParameters_t *parameters)
{
    return parameters ? parameters->failure : (TbSymbolDwarfParametersFailure_t) {0};
}


bool tb_symbol_dwarf_parameters_cancel(TbSymbolDwarfParameters_t *parameters)
{
    if (!parameters || parameters->retiring || parameters->status != TB_SYMBOL_DWARF_PARAMETERS_PENDING)
        return false;
    parameters->status = TB_SYMBOL_DWARF_PARAMETERS_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_parameters_progress(const TbSymbolDwarfParameters_t *parameters)
{
    return parameters ? parameters->progress : 0;
}


bool tb_symbol_dwarf_parameters_discard(TbSymbolDwarfParameters_t *parameters)
{
    if (!parameters)
        return true;
    if (!parameters->retiring) {
        parameters->retiring = true;
        tb_symbol_parameter_source_discard(&parameters->selection);
        tb_symbol_parameter_links_discard(&parameters->correspondence);
        return false;
    }
    if (parameters->graphs && parameters->retiring_graph < parameters->total) {
        TbSymbolDwarfSemantics_t **child = &parameters->graphs[parameters->retiring_graph].owner;
        if (!*child || tb_symbol_dwarf_semantics_discard(*child)) {
            *child = NULL;
            ++parameters->retiring_graph;
        }
        return false;
    }
    if (parameters->scopes && parameters->retiring_scope < parameters->callables.count) {
        free(parameters->scopes[parameters->retiring_scope++].arena);
        return false;
    }

    free(parameters->slots);
    free(parameters->reachable);
    free(parameters->links);
    free(parameters->facts);
    free(parameters->graphs);
    free(parameters->inventories);
    free(parameters->scopes);
    (void)tb_symbol_budget_release(parameters->construction, parameters->allocation + sizeof(*parameters));
    free(parameters);

    return true;
}
