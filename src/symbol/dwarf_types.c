#include "symbol/dwarf_types.h"

#include <stdlib.h>

typedef struct {
    TbSymbolDwarfSemantics_t       *owned;
    const TbSymbolDwarfSemantics_t *context;
    TbSymbolDwarfNames_t           *names;
    TbSymbolDwarfReferences_t      *references;
} TypeNode_t;

typedef enum {
    TYPE_ALLOCATE,
    TYPE_RECIPE,
    TYPE_SEMANTICS,
    TYPE_NAMES,
    TYPE_REFERENCES
} TypePhase_e;

struct tb_symbol_dwarf_type {
    TbSymbolDwarfTypeRequest_t  request;
    TbSymbolBudget_t           *construction;
    TbSymbolDwarfTypeView_t     view;
    TbSymbolDwarfTypeFailure_t  failure;
    TbSymbolTypeRecipe_t        recipe;
    TbSymbolTypeRecipeNode_t   *arena;
    TypeNode_t                 *nodes;
    size_t                      capacity;
    size_t                      count;
    size_t                      allocation;
    size_t                      retiring_node;
    uint64_t                    progress;
    TypePhase_e                 phase;
    TbSymbolDwarfTypeStatus_e   status;
    bool                        retiring;
};

static bool same_capture(TbSymbolArtifactCapture_t left, TbSymbolArtifactCapture_t right)
{
    return left.context == right.context && left.revision == right.revision &&
        left.content == right.content && left.content_revision == right.content_revision &&
        left.slot == right.slot && left.backing.bytes == right.backing.bytes &&
        left.backing.key.device == right.backing.key.device &&
        left.backing.key.inode == right.backing.key.inode;
}


static bool dependencies(const TbSymbolDwarfType_t *type)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;

    return tb_symbol_dwarf_sources_capture(type->request.names.sources, &capture) &&
        tb_symbol_dwarf_semantics_view(type->request.names.semantics, &semantic) &&
        same_capture(capture, type->view.capture) && same_capture(capture, semantic.capture);
}


static void fail(TbSymbolDwarfType_t *type, TbSymbolDwarfTypeStatus_e status, TbSymbolDwarfTypeStage_e stage)
{
    type->status        = status;
    type->failure.stage = stage;
    type->failure.node  = type->count ? type->count - 1 : 0;
}


TbSymbolDwarfType_t *tb_symbol_dwarf_type_create(TbSymbolDwarfTypeRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;
    TbSymbolDwarfSourceCoverage_t coverage;
    const TbSymbolSectionsView_t *directory = &request.names.directory;
    if (!construction || !request.nodes || !request.names.text_bytes || request.names.descriptor < 0 ||
        !request.limits.scope_nodes || !request.limits.scope_edges ||
        !request.limits.relationship_nodes || !request.limits.inline_facts ||
        (request.association_count && !request.associations) ||
        request.association_count > SIZE_MAX / sizeof(*request.associations) ||
        !tb_symbol_dwarf_sources_capture(request.names.sources, &capture) ||
        !tb_symbol_dwarf_sources_coverage(request.names.sources, &coverage) || !coverage.dies ||
        !tb_symbol_dwarf_semantics_view(request.names.semantics, &semantic) ||
        !same_capture(capture, semantic.capture) || !semantic.scopes.node_count ||
        !directory->header || !directory->layout || !directory->entries ||
        directory->count != directory->layout->sections.count ||
        directory->backing.bytes != directory->header->file_bytes ||
        directory->backing.bytes != capture.backing.bytes ||
        directory->backing.key.device != capture.backing.key.device ||
        directory->backing.key.inode != capture.backing.key.inode) {
        return NULL;
    }
    uint64_t roles[] = {request.names.string_section, request.names.line_string_section,
        request.names.offset_section};
    for (size_t i = 0; i < sizeof(roles) / sizeof(*roles); ++i) {
        if (roles[i] != UINT64_MAX && (!roles[i] || roles[i] >= directory->count))
            return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfType_t)))
        return NULL;
    TbSymbolDwarfType_t *type = calloc(1, sizeof(*type));
    if (!type) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfType_t));
        return NULL;
    }
    type->request      = request;
    type->construction = construction;
    type->view.capture = capture;
    type->capacity     = request.nodes < coverage.dies ? request.nodes : coverage.dies;

    return type;
}


static void recipe_status(TbSymbolDwarfType_t *type, TbSymbolTypeRecipeStatus_e status)
{
    switch (status) {
    case TB_SYMBOL_TYPE_PENDING:
    case TB_SYMBOL_TYPE_GRAPH:
    case TB_SYMBOL_TYPE_NAME:
    case TB_SYMBOL_TYPE_REFERENCES: return;
    case TB_SYMBOL_TYPE_READY:
    case TB_SYMBOL_TYPE_PARTIAL:
        if (!tb_symbol_type_recipe_view(&type->recipe, &type->view.recipe)) {
            fail(type, TB_SYMBOL_DWARF_TYPE_INVALID, TB_SYMBOL_DWARF_TYPE_RECIPE);
            return;
        }
        type->status = status == TB_SYMBOL_TYPE_READY ? TB_SYMBOL_DWARF_TYPE_READY :
            TB_SYMBOL_DWARF_TYPE_PARTIAL;
        return;
    default: break;
    }
    (void)tb_symbol_type_recipe_failure(&type->recipe, &type->failure.recipe);
    TbSymbolDwarfTypeStatus_e outcome = TB_SYMBOL_DWARF_TYPE_INVALID;
    switch (status) {
    case TB_SYMBOL_TYPE_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_TYPE_UNSUPPORTED; break;
    case TB_SYMBOL_TYPE_CONFLICT: outcome = TB_SYMBOL_DWARF_TYPE_CONFLICT; break;
    case TB_SYMBOL_TYPE_DEPENDENCY: outcome = TB_SYMBOL_DWARF_TYPE_DEPENDENCY; break;
    case TB_SYMBOL_TYPE_MALFORMED: outcome = TB_SYMBOL_DWARF_TYPE_MALFORMED; break;
    case TB_SYMBOL_TYPE_RESOURCE: outcome = TB_SYMBOL_DWARF_TYPE_RESOURCE; break;
    case TB_SYMBOL_TYPE_OPERATIONAL: outcome = TB_SYMBOL_DWARF_TYPE_OPERATIONAL; break;
    default: break;
    }
    fail(type, outcome, TB_SYMBOL_DWARF_TYPE_RECIPE);
}


static void allocate(TbSymbolDwarfType_t *type)
{
    size_t count = type->capacity;
    size_t stride = sizeof(*type->arena) + sizeof(*type->nodes);
    if (!count || count > (SIZE_MAX - sizeof(*type)) / stride ||
        !tb_symbol_budget_reserve(type->construction, count * stride)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_RESOURCE, TB_SYMBOL_DWARF_TYPE_ALLOCATION);
        return;
    }
    type->allocation = count * stride;
    type->arena = calloc(count, sizeof(*type->arena));
    type->nodes = calloc(count, sizeof(*type->nodes));
    if (!type->arena || !type->nodes) {
        fail(type, TB_SYMBOL_DWARF_TYPE_RESOURCE, TB_SYMBOL_DWARF_TYPE_ALLOCATION);
        return;
    }
    TbSymbolDwarfSemanticView_t semantic;
    if (!tb_symbol_dwarf_semantics_view(type->request.names.semantics, &semantic)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_DEPENDENCY, TB_SYMBOL_DWARF_TYPE_SEMANTICS);
        return;
    }
    type->nodes[0].context = type->request.names.semantics;
    type->count = 1;
    recipe_status(type, tb_symbol_type_recipe_init(&type->recipe, semantic.scopes.nodes[0].relationships,
        type->arena, count));
    type->phase = TYPE_RECIPE;
}


static void begin_child(TbSymbolDwarfType_t *type, TbSymbolTypeRecipeStatus_e status)
{
    if (status != TB_SYMBOL_TYPE_GRAPH && status != TB_SYMBOL_TYPE_NAME &&
        status != TB_SYMBOL_TYPE_REFERENCES) {
        recipe_status(type, status);
        return;
    }
    TbSymbolReferenceTarget_t record;
    if (!tb_symbol_type_recipe_need(&type->recipe, &record)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_INVALID, TB_SYMBOL_DWARF_TYPE_RECIPE);
        return;
    }
    if (status == TB_SYMBOL_TYPE_GRAPH) {
        if (type->count == type->capacity) {
            fail(type, TB_SYMBOL_DWARF_TYPE_RESOURCE, TB_SYMBOL_DWARF_TYPE_ALLOCATION);
            return;
        }
        TbSymbolDwarfSemanticsRequest_t request = {
            .sources           = type->request.names.sources,
            .selected          = record,
            .associations      = type->request.associations,
            .association_count = type->request.association_count,
            .limits            = type->request.limits
        };
        TypeNode_t *node = &type->nodes[type->count++];
        node->owned = tb_symbol_dwarf_semantics_create(request, type->construction);
        node->context = node->owned;
        if (!node->owned) {
            fail(type, TB_SYMBOL_DWARF_TYPE_RESOURCE, TB_SYMBOL_DWARF_TYPE_ALLOCATION);
            return;
        }
        type->phase = TYPE_SEMANTICS;
    } else if (status == TB_SYMBOL_TYPE_NAME) {
        TbSymbolDwarfNamesRequest_t request = type->request.names;
        TypeNode_t *node = &type->nodes[type->count - 1];
        request.semantics = node->context;
        node->names = tb_symbol_dwarf_names_create(request, type->construction);
        if (!node->names) {
            fail(type, TB_SYMBOL_DWARF_TYPE_RESOURCE, TB_SYMBOL_DWARF_TYPE_ALLOCATION);
            return;
        }
        type->phase = TYPE_NAMES;
    } else if (status == TB_SYMBOL_TYPE_REFERENCES) {
        TypeNode_t *node = &type->nodes[type->count - 1];
        TbSymbolDwarfReferencesRequest_t request = {
            .sources           = type->request.names.sources,
            .semantics         = node->context,
            .associations      = type->request.associations,
            .association_count = type->request.association_count,
            .field             = TB_SYMBOL_INHERIT_TYPE
        };
        node->references = tb_symbol_dwarf_references_create(request, type->construction);
        if (!node->references) {
            fail(type, TB_SYMBOL_DWARF_TYPE_RESOURCE, TB_SYMBOL_DWARF_TYPE_ALLOCATION);
            return;
        }
        type->phase = TYPE_REFERENCES;
    } else {
        recipe_status(type, status);
    }
}


static void semantics(TbSymbolDwarfType_t *type)
{
    TypeNode_t *node = &type->nodes[type->count - 1];
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(node->owned, 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status != TB_SYMBOL_SEMANTIC_READY) {
        type->failure.semantics = tb_symbol_dwarf_semantics_failure(node->owned);
        TbSymbolDwarfTypeStatus_e outcome = TB_SYMBOL_DWARF_TYPE_INVALID;
        switch (status) {
        case TB_SYMBOL_SEMANTIC_DEPENDENCY: outcome = TB_SYMBOL_DWARF_TYPE_DEPENDENCY; break;
        case TB_SYMBOL_SEMANTIC_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_TYPE_UNSUPPORTED; break;
        case TB_SYMBOL_SEMANTIC_CONFLICT: outcome = TB_SYMBOL_DWARF_TYPE_CONFLICT; break;
        case TB_SYMBOL_SEMANTIC_MALFORMED: outcome = TB_SYMBOL_DWARF_TYPE_MALFORMED; break;
        case TB_SYMBOL_SEMANTIC_RESOURCE: outcome = TB_SYMBOL_DWARF_TYPE_RESOURCE; break;
        default: break;
        }
        fail(type, outcome, TB_SYMBOL_DWARF_TYPE_SEMANTICS);
        return;
    }
    TbSymbolDwarfSemanticView_t view;
    if (!tb_symbol_dwarf_semantics_view(node->context, &view)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_INVALID, TB_SYMBOL_DWARF_TYPE_SEMANTICS);
        return;
    }
    recipe_status(type, tb_symbol_type_recipe_graph(&type->recipe, &view.scopes.nodes[0].relationships));
    type->phase = TYPE_RECIPE;
}


static void names(TbSymbolDwarfType_t *type, size_t max_bytes, bool *advanced)
{
    TypeNode_t *node = &type->nodes[type->count - 1];
    uint64_t before = tb_symbol_dwarf_names_progress(node->names);
    TbSymbolDwarfNamesStatus_e status = tb_symbol_dwarf_names_step(node->names, max_bytes);
    *advanced = before != tb_symbol_dwarf_names_progress(node->names);
    if (status == TB_SYMBOL_DWARF_NAMES_PENDING)
        return;
    if (status != TB_SYMBOL_DWARF_NAMES_READY && status != TB_SYMBOL_DWARF_NAMES_PARTIAL) {
        type->failure.names = tb_symbol_dwarf_names_failure(node->names);
        TbSymbolDwarfTypeStatus_e outcome = TB_SYMBOL_DWARF_TYPE_INVALID;
        switch (status) {
        case TB_SYMBOL_DWARF_NAMES_DEPENDENCY: outcome = TB_SYMBOL_DWARF_TYPE_DEPENDENCY; break;
        case TB_SYMBOL_DWARF_NAMES_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_TYPE_UNSUPPORTED; break;
        case TB_SYMBOL_DWARF_NAMES_CONFLICT: outcome = TB_SYMBOL_DWARF_TYPE_CONFLICT; break;
        case TB_SYMBOL_DWARF_NAMES_MALFORMED: outcome = TB_SYMBOL_DWARF_TYPE_MALFORMED; break;
        case TB_SYMBOL_DWARF_NAMES_RESOURCE: outcome = TB_SYMBOL_DWARF_TYPE_RESOURCE; break;
        case TB_SYMBOL_DWARF_NAMES_OPERATIONAL: outcome = TB_SYMBOL_DWARF_TYPE_OPERATIONAL; break;
        default: break;
        }
        fail(type, outcome, TB_SYMBOL_DWARF_TYPE_NAMES);
        return;
    }
    if (!tb_symbol_dwarf_names_view(node->names, &type->view.leaf)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_INVALID, TB_SYMBOL_DWARF_TYPE_NAMES);
        return;
    }
    TbSymbolDwarfNamesView_t *leaf = &type->view.leaf;
    recipe_status(type, tb_symbol_type_recipe_name(&type->recipe, leaf->selected,
        leaf->qualification_status, leaf->qualification_status == TB_SYMBOL_QUALIFIED_READY ?
            &leaf->qualification : NULL));
    type->view.leaf_available = type->status == TB_SYMBOL_DWARF_TYPE_READY;
    type->phase = TYPE_RECIPE;
}


static void references(TbSymbolDwarfType_t *type)
{
    TypeNode_t *node = &type->nodes[type->count - 1];
    TbSymbolDwarfReferencesStatus_e status = tb_symbol_dwarf_references_step(node->references, 256);
    if (status == TB_SYMBOL_DWARF_REFERENCES_PENDING)
        return;
    if (status != TB_SYMBOL_DWARF_REFERENCES_FOUND && status != TB_SYMBOL_DWARF_REFERENCES_ABSENT) {
        type->failure.references = tb_symbol_dwarf_references_failure(node->references);
        TbSymbolDwarfTypeStatus_e outcome = TB_SYMBOL_DWARF_TYPE_INVALID;
        switch (status) {
        case TB_SYMBOL_DWARF_REFERENCES_CONFLICT: outcome = TB_SYMBOL_DWARF_TYPE_CONFLICT; break;
        case TB_SYMBOL_DWARF_REFERENCES_DEPENDENCY: outcome = TB_SYMBOL_DWARF_TYPE_DEPENDENCY; break;
        case TB_SYMBOL_DWARF_REFERENCES_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_TYPE_UNSUPPORTED; break;
        case TB_SYMBOL_DWARF_REFERENCES_MALFORMED: outcome = TB_SYMBOL_DWARF_TYPE_MALFORMED; break;
        case TB_SYMBOL_DWARF_REFERENCES_RESOURCE: outcome = TB_SYMBOL_DWARF_TYPE_RESOURCE; break;
        default: break;
        }
        fail(type, outcome, TB_SYMBOL_DWARF_TYPE_REFERENCES);
        return;
    }
    TbSymbolInheritedReferenceView_t view;
    if (!tb_symbol_dwarf_references_view(node->references, &view)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_INVALID, TB_SYMBOL_DWARF_TYPE_REFERENCES);
        return;
    }
    recipe_status(type, tb_symbol_type_recipe_references(&type->recipe, view.selected,
        status == TB_SYMBOL_DWARF_REFERENCES_FOUND ? TB_SYMBOL_INHERITED_REFERENCE_FOUND :
            TB_SYMBOL_INHERITED_REFERENCE_ABSENT, &view));
    type->phase = TYPE_RECIPE;
}


TbSymbolDwarfTypeStatus_e tb_symbol_dwarf_type_step(TbSymbolDwarfType_t *type, size_t max_bytes)
{
    if (!type || type->retiring || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_DWARF_TYPE_INVALID;
    if (!dependencies(type)) {
        fail(type, TB_SYMBOL_DWARF_TYPE_DEPENDENCY, TB_SYMBOL_DWARF_TYPE_SEMANTICS);
        return type->status;
    }
    if (type->status != TB_SYMBOL_DWARF_TYPE_PENDING)
        return type->status;
    if (type->progress == UINT64_MAX) {
        fail(type, TB_SYMBOL_DWARF_TYPE_INVALID, TB_SYMBOL_DWARF_TYPE_PROGRESS);
        return type->status;
    }
    bool advanced = true;
    switch (type->phase) {
    case TYPE_ALLOCATE: allocate(type); break;
    case TYPE_RECIPE: begin_child(type, tb_symbol_type_recipe_step(&type->recipe, 256)); break;
    case TYPE_SEMANTICS: semantics(type); break;
    case TYPE_NAMES: names(type, max_bytes, &advanced); break;
    case TYPE_REFERENCES: references(type); break;
    }
    if (advanced)
        ++type->progress;

    return type->status;
}


bool tb_symbol_dwarf_type_view(const TbSymbolDwarfType_t *type, TbSymbolDwarfTypeView_t *view)
{
    if (!type || !view || type->retiring || !dependencies(type) ||
        (type->status != TB_SYMBOL_DWARF_TYPE_READY && type->status != TB_SYMBOL_DWARF_TYPE_PARTIAL)) {
        return false;
    }
    *view = type->view;

    return true;
}


TbSymbolDwarfTypeFailure_t tb_symbol_dwarf_type_failure(const TbSymbolDwarfType_t *type)
{
    return type ? type->failure : (TbSymbolDwarfTypeFailure_t) {0};
}


bool tb_symbol_dwarf_type_cancel(TbSymbolDwarfType_t *type)
{
    if (!type || type->retiring || type->status != TB_SYMBOL_DWARF_TYPE_PENDING)
        return false;
    type->status = TB_SYMBOL_DWARF_TYPE_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_type_progress(const TbSymbolDwarfType_t *type)
{
    return type ? type->progress : 0;
}


bool tb_symbol_dwarf_type_discard(TbSymbolDwarfType_t *type)
{
    if (!type)
        return true;
    if (!type->retiring) {
        type->retiring = true;
        tb_symbol_type_recipe_discard(&type->recipe);
        return false;
    }
    if (type->nodes && type->retiring_node < type->count) {
        TypeNode_t *node = &type->nodes[type->retiring_node];
        if (node->names) {
            if (tb_symbol_dwarf_names_discard(node->names))
                node->names = NULL;
        } else if (node->references) {
            tb_symbol_dwarf_references_destroy(node->references);
            node->references = NULL;
        } else if (node->owned) {
            if (tb_symbol_dwarf_semantics_discard(node->owned))
                node->owned = NULL;
        } else {
            ++type->retiring_node;
        }
        return false;
    }
    free(type->nodes);
    free(type->arena);
    (void)tb_symbol_budget_release(type->construction, type->allocation + sizeof(*type));
    free(type);

    return true;
}
