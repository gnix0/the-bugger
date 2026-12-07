#include "symbol/dwarf_callable.h"

#include <stdlib.h>
#include <string.h>

typedef struct callable_work {
    struct callable_work        *next;
    TbSymbolCallableNeed_t       need;
    TbSymbolDwarfSemantics_t    *semantics;
    TbSymbolDwarfReferences_t   *references;
    TbSymbolDwarfType_t         *type;
    TbSymbolInheritedFlag_t      flag;
    TbSymbolInheritedFlagSlot_t *slots;
    size_t                       allocation;
} CallableWork_t;

typedef enum {
    CALLABLE_PARAMETERS,
    CALLABLE_NAMES,
    CALLABLE_LANGUAGE_LOOKUP,
    CALLABLE_LANGUAGE,
    CALLABLE_RECIPE,
    CALLABLE_SEMANTICS,
    CALLABLE_REFERENCES,
    CALLABLE_FLAG,
    CALLABLE_FLAG_LOOKUP,
    CALLABLE_TYPE,
    CALLABLE_RENDER
} CallablePhase_e;

typedef enum {
    RENDER_NAME,
    RENDER_OPEN,
    RENDER_PARAMETER,
    RENDER_LABEL,
    RENDER_TYPE_FIND,
    RENDER_TYPE_NODE,
    RENDER_TYPE_CLOSE,
    RENDER_PARAMETER_CLOSE,
    RENDER_RESULT,
    RENDER_MEMBER,
    RENDER_MEMBER_VALUE,
    RENDER_CV,
    RENDER_CV_VALUE,
    RENDER_REF,
    RENDER_REF_VALUE,
    RENDER_PARTIAL,
    RENDER_DONE
} RenderPhase_e;

typedef struct {
    RenderPhase_e                 phase;
    RenderPhase_e                 after_type;
    const TbSymbolCallableType_t *type;
    CallableWork_t               *work;
    TbSymbolDwarfTypeView_t       type_view;
    TbSymbolMatchText_t           token;
    size_t                        copied;
    size_t                        parameter;
    size_t                        node;
    size_t                        closing;
    bool                          separator;
    bool                          result_started;
} SignatureCursor_t;

struct tb_symbol_dwarf_callable {
    TbSymbolDwarfCallableRequest_t  request;
    TbSymbolBudget_t               *construction;
    TbSymbolDwarfCallableView_t     view;
    TbSymbolDwarfCallableFailure_t  failure;
    TbSymbolDwarfParameters_t      *parameters;
    TbSymbolDwarfParametersView_t   parameter_view;
    TbSymbolDwarfNames_t           *names;
    TbSymbolDwarfSourceLookup_t     lookup;
    TbSymbolDwarfSourceView_t       source;
    TbSymbolConstant_t              language;
    TbSymbolCallable_t              recipe;
    TbSymbolCallableParameter_t    *arena;
    CallableWork_t                 *work;
    CallableWork_t                 *active;
    SignatureCursor_t               render;
    unsigned char                  *signature;
    size_t                          arena_bytes;
    size_t                          signature_bytes;
    size_t                          signature_used;
    uint64_t                        progress;
    CallablePhase_e                 phase;
    TbSymbolDwarfCallableStatus_e   status;
    bool                            copying;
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


static bool same_record(TbSymbolReferenceTarget_t left, TbSymbolReferenceTarget_t right)
{
    return left.backing.key.device == right.backing.key.device &&
        left.backing.key.inode == right.backing.key.inode && left.backing.bytes == right.backing.bytes &&
        left.section_index == right.section_index && left.unit_offset == right.unit_offset &&
        left.record_offset == right.record_offset && left.entry_index == right.entry_index;
}


static bool dependencies(const TbSymbolDwarfCallable_t *callable)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;

    return tb_symbol_dwarf_sources_capture(callable->request.type.names.sources, &capture) &&
        tb_symbol_dwarf_semantics_view(callable->request.type.names.semantics, &semantic) &&
        same_capture(capture, callable->view.capture) && same_capture(capture, semantic.capture);
}


static void fail(TbSymbolDwarfCallable_t *callable, TbSymbolDwarfCallableStatus_e status,
    TbSymbolDwarfCallableStage_e stage)
{
    callable->status        = status;
    callable->failure.stage = stage;
    if (callable->active)
        callable->failure.need = callable->active->need;
}


static void recipe_status(TbSymbolDwarfCallable_t *callable, TbSymbolCallableStatus_e status)
{
    if (status <= TB_SYMBOL_CALLABLE_TYPE)
        return;
    if (status == TB_SYMBOL_CALLABLE_READY || status == TB_SYMBOL_CALLABLE_PARTIAL) {
        if (!tb_symbol_callable_view(&callable->recipe, &callable->view.recipe)) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_RECIPE);
            return;
        }
        callable->phase = CALLABLE_RENDER;
        return;
    }
    (void)tb_symbol_callable_failure(&callable->recipe, &callable->failure.recipe);
    TbSymbolDwarfCallableStatus_e outcome = TB_SYMBOL_DWARF_CALLABLE_INVALID;
    switch (status) {
    case TB_SYMBOL_CALLABLE_CONFLICT: outcome = TB_SYMBOL_DWARF_CALLABLE_CONFLICT; break;
    case TB_SYMBOL_CALLABLE_DEPENDENCY: outcome = TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY; break;
    case TB_SYMBOL_CALLABLE_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED; break;
    case TB_SYMBOL_CALLABLE_MALFORMED: outcome = TB_SYMBOL_DWARF_CALLABLE_MALFORMED; break;
    case TB_SYMBOL_CALLABLE_RESOURCE: outcome = TB_SYMBOL_DWARF_CALLABLE_RESOURCE; break;
    case TB_SYMBOL_CALLABLE_OPERATIONAL: outcome = TB_SYMBOL_DWARF_CALLABLE_OPERATIONAL; break;
    default: break;
    }
    fail(callable, outcome, TB_SYMBOL_DWARF_CALLABLE_RECIPE);
}


TbSymbolDwarfCallable_t *tb_symbol_dwarf_callable_create(TbSymbolDwarfCallableRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolArtifactCapture_t capture;
    TbSymbolDwarfSemanticView_t semantic;
    const TbSymbolDwarfTypeRequest_t *type = &request.type;
    const TbSymbolSectionsView_t *directory = &type->names.directory;
    if (!construction || !request.parameters || !request.relationship_records || !request.signature_bytes ||
        !type->nodes || !type->names.text_bytes || type->names.descriptor < 0 ||
        !type->limits.scope_nodes || !type->limits.scope_edges ||
        !type->limits.relationship_nodes || !type->limits.inline_facts ||
        (type->association_count && !type->associations) ||
        type->association_count > SIZE_MAX / sizeof(*type->associations) ||
        !tb_symbol_dwarf_sources_capture(type->names.sources, &capture) ||
        !tb_symbol_dwarf_semantics_view(type->names.semantics, &semantic) ||
        !same_capture(capture, semantic.capture) || !semantic.scopes.node_count ||
        (semantic.entity.tag != 0x2e && semantic.entity.tag != 0x1d) ||
        !directory->header || !directory->layout || !directory->entries ||
        directory->count != directory->layout->sections.count ||
        directory->backing.bytes != directory->header->file_bytes ||
        directory->backing.bytes != capture.backing.bytes ||
        directory->backing.key.device != capture.backing.key.device ||
        directory->backing.key.inode != capture.backing.key.inode) {
        return NULL;
    }
    uint64_t roles[] = {type->names.string_section, type->names.line_string_section,
        type->names.offset_section};
    for (size_t i = 0; i < sizeof(roles) / sizeof(*roles); ++i) {
        if (roles[i] != UINT64_MAX && (!roles[i] || roles[i] >= directory->count))
            return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfCallable_t)))
        return NULL;

    TbSymbolDwarfCallable_t *callable = calloc(1, sizeof(*callable));
    if (!callable) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfCallable_t));
        return NULL;
    }
    callable->request      = request;
    callable->construction = construction;
    callable->view.capture = capture;

    return callable;
}


static void parameters(TbSymbolDwarfCallable_t *callable)
{
    if (!callable->parameters) {
        TbSymbolDwarfParametersRequest_t request = {
            .sources              = callable->request.type.names.sources,
            .semantics            = callable->request.type.names.semantics,
            .associations         = callable->request.type.associations,
            .association_count    = callable->request.type.association_count,
            .limits               = callable->request.type.limits,
            .parameters           = callable->request.parameters,
            .relationship_records = callable->request.relationship_records
        };
        callable->parameters = tb_symbol_dwarf_parameters_create(request, callable->construction);
        if (!callable->parameters)
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    TbSymbolDwarfParametersStatus_e status = tb_symbol_dwarf_parameters_step(callable->parameters, 256);
    if (status == TB_SYMBOL_DWARF_PARAMETERS_PENDING)
        return;
    if (status == TB_SYMBOL_DWARF_PARAMETERS_READY || status == TB_SYMBOL_DWARF_PARAMETERS_PARTIAL) {
        if (!tb_symbol_dwarf_parameters_view(callable->parameters, &callable->parameter_view)) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_PARAMETERS);
            return;
        }
        callable->phase = CALLABLE_NAMES;
        return;
    }
    callable->failure.parameters = tb_symbol_dwarf_parameters_failure(callable->parameters);
    TbSymbolDwarfCallableStatus_e outcome = TB_SYMBOL_DWARF_CALLABLE_INVALID;
    switch (status) {
    case TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY: outcome = TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY; break;
    case TB_SYMBOL_DWARF_PARAMETERS_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED; break;
    case TB_SYMBOL_DWARF_PARAMETERS_CONFLICT: outcome = TB_SYMBOL_DWARF_CALLABLE_CONFLICT; break;
    case TB_SYMBOL_DWARF_PARAMETERS_MALFORMED: outcome = TB_SYMBOL_DWARF_CALLABLE_MALFORMED; break;
    case TB_SYMBOL_DWARF_PARAMETERS_RESOURCE: outcome = TB_SYMBOL_DWARF_CALLABLE_RESOURCE; break;
    default: break;
    }
    fail(callable, outcome, TB_SYMBOL_DWARF_CALLABLE_PARAMETERS);
}


static void start_lookup(TbSymbolDwarfCallable_t *callable, TbSymbolReferenceTarget_t record,
    CallablePhase_e phase)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_record_init(&callable->lookup,
        callable->request.type.names.sources, record);
    if (status != TB_SYMBOL_REFERENCE_PENDING) {
        callable->failure.lookup = status;
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_LOOKUP);
        return;
    }
    callable->phase = phase;
}


static void names(TbSymbolDwarfCallable_t *callable, size_t max_bytes, bool *advanced)
{
    if (!callable->names) {
        callable->names = tb_symbol_dwarf_names_create(callable->request.type.names, callable->construction);
        if (!callable->names)
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    uint64_t before = tb_symbol_dwarf_names_progress(callable->names);
    TbSymbolDwarfNamesStatus_e status = tb_symbol_dwarf_names_step(callable->names, max_bytes);
    *advanced = before != tb_symbol_dwarf_names_progress(callable->names);
    if (status == TB_SYMBOL_DWARF_NAMES_PENDING)
        return;
    if (status == TB_SYMBOL_DWARF_NAMES_READY || status == TB_SYMBOL_DWARF_NAMES_PARTIAL) {
        if (!tb_symbol_dwarf_names_view(callable->names, &callable->view.names)) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_NAMES);
            return;
        }
        if (callable->view.names.qualification_status != TB_SYMBOL_QUALIFIED_READY) {
            callable->failure.names = (TbSymbolDwarfNamesFailure_t) {
                .stage                = TB_SYMBOL_DWARF_NAMES_QUALIFICATION,
                .record               = callable->view.names.selected,
                .qualification_status = callable->view.names.qualification_status,
                .qualification        = callable->view.names.qualification_failure
            };
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED, TB_SYMBOL_DWARF_CALLABLE_NAMES);
            return;
        }
        size_t selected = callable->parameter_view.source.selected_scope;
        if (selected == SIZE_MAX)
            selected = 0;
        start_lookup(callable,
            callable->parameter_view.source.correspondence.callables.nodes[selected].record,
            CALLABLE_LANGUAGE_LOOKUP);
        return;
    }
    callable->failure.names = tb_symbol_dwarf_names_failure(callable->names);
    TbSymbolDwarfCallableStatus_e outcome = TB_SYMBOL_DWARF_CALLABLE_INVALID;
    switch (status) {
    case TB_SYMBOL_DWARF_NAMES_DEPENDENCY: outcome = TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY; break;
    case TB_SYMBOL_DWARF_NAMES_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED; break;
    case TB_SYMBOL_DWARF_NAMES_CONFLICT: outcome = TB_SYMBOL_DWARF_CALLABLE_CONFLICT; break;
    case TB_SYMBOL_DWARF_NAMES_MALFORMED: outcome = TB_SYMBOL_DWARF_CALLABLE_MALFORMED; break;
    case TB_SYMBOL_DWARF_NAMES_RESOURCE: outcome = TB_SYMBOL_DWARF_CALLABLE_RESOURCE; break;
    case TB_SYMBOL_DWARF_NAMES_OPERATIONAL: outcome = TB_SYMBOL_DWARF_CALLABLE_OPERATIONAL; break;
    default: break;
    }
    fail(callable, outcome, TB_SYMBOL_DWARF_CALLABLE_NAMES);
}


static void lookup(TbSymbolDwarfCallable_t *callable)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_lookup_step(&callable->lookup, 256);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    TbSymbolReferenceTarget_t record;
    if (status != TB_SYMBOL_REFERENCE_FOUND ||
        !tb_symbol_dwarf_source_lookup_view(&callable->lookup, &callable->source, &record)) {
        callable->failure.lookup = status;
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY, TB_SYMBOL_DWARF_CALLABLE_LOOKUP);
        return;
    }
    if (callable->phase == CALLABLE_FLAG_LOOKUP) {
        if (tb_symbol_inherited_flag_source(&callable->active->flag, &callable->source.units,
                &callable->source.tree, callable->source.unit_index) != TB_SYMBOL_FLAG_PENDING) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_FLAG);
            return;
        }
        callable->phase = CALLABLE_FLAG;
    } else {
        if (tb_symbol_constant_init(&callable->language, callable->source.tree, 0,
                TB_SYMBOL_CONSTANT_LANGUAGE) != TB_SYMBOL_CONSTANT_PENDING) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_LANGUAGE);
            return;
        }
        callable->phase = CALLABLE_LANGUAGE;
    }
}


static void language(TbSymbolDwarfCallable_t *callable)
{
    TbSymbolConstantStatus_e status = tb_symbol_constant_step(&callable->language, 256);
    if (status == TB_SYMBOL_CONSTANT_SCHEMA) {
        TbSymbolAbbrevView_t schema;
        if (!tb_symbol_abbrev_view(callable->source.abbrev, &schema)) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY, TB_SYMBOL_DWARF_CALLABLE_LANGUAGE);
            return;
        }
        (void)tb_symbol_constant_schema(&callable->language, &schema);
        return;
    }
    if (status == TB_SYMBOL_CONSTANT_PENDING)
        return;
    TbSymbolConstantView_t value;
    if (status != TB_SYMBOL_CONSTANT_FOUND || !tb_symbol_constant_view(&callable->language, &value)) {
        (void)tb_symbol_constant_selection(&callable->language, &callable->failure.language);
        TbSymbolDwarfCallableStatus_e outcome = status == TB_SYMBOL_CONSTANT_CONFLICT ?
            TB_SYMBOL_DWARF_CALLABLE_CONFLICT : status == TB_SYMBOL_CONSTANT_MALFORMED ?
            TB_SYMBOL_DWARF_CALLABLE_MALFORMED : status == TB_SYMBOL_CONSTANT_DEPENDENCY ?
            TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY : TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED;
        fail(callable, outcome, TB_SYMBOL_DWARF_CALLABLE_LANGUAGE);
        return;
    }
    size_t selected = callable->parameter_view.source.selected_scope;
    size_t count = selected == SIZE_MAX ? 0 :
        callable->parameter_view.source.correspondence.scopes[selected].count;
    if (!count)
        count = 1;
    if (count > (SIZE_MAX - sizeof(*callable)) / sizeof(*callable->arena) ||
        !tb_symbol_budget_reserve(callable->construction, count * sizeof(*callable->arena))) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    callable->arena_bytes = count * sizeof(*callable->arena);
    callable->arena = calloc(count, sizeof(*callable->arena));
    if (!callable->arena) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    recipe_status(callable, tb_symbol_callable_init(&callable->recipe, (TbSymbolCallableInput_t) {
        .source   = callable->parameter_view.source,
        .name     = callable->view.names.qualification,
        .language = value
    }, callable->arena, count));
    callable->phase = CALLABLE_RECIPE;
}


static void begin_work(TbSymbolDwarfCallable_t *callable, TbSymbolCallableNeed_t need)
{
    if (!tb_symbol_budget_reserve(callable->construction, sizeof(CallableWork_t))) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    CallableWork_t *work = calloc(1, sizeof(*work));
    if (!work) {
        (void)tb_symbol_budget_release(callable->construction, sizeof(CallableWork_t));
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    work->need = need;
    work->next = callable->work;
    callable->work   = work;
    callable->active = work;
    if (need.kind == TB_SYMBOL_CALLABLE_FLAG) {
        size_t count = need.graph.count;
        if (!count || count > (SIZE_MAX - sizeof(*work)) / sizeof(*work->slots) ||
            !tb_symbol_budget_reserve(callable->construction, count * sizeof(*work->slots))) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
            return;
        }
        work->allocation = count * sizeof(*work->slots);
        work->slots = calloc(count, sizeof(*work->slots));
        if (!work->slots) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
            return;
        }
        if (tb_symbol_inherited_flag_init(&work->flag, need.graph, need.field, work->slots, count) !=
            TB_SYMBOL_FLAG_PENDING) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_FLAG);
            return;
        }
        callable->phase = CALLABLE_FLAG;
        return;
    }
    TbSymbolDwarfSemanticsRequest_t request = {
        .sources           = callable->request.type.names.sources,
        .selected          = need.record,
        .associations      = callable->request.type.associations,
        .association_count = callable->request.type.association_count,
        .limits            = callable->request.type.limits
    };
    work->semantics = tb_symbol_dwarf_semantics_create(request, callable->construction);
    if (!work->semantics) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
        return;
    }
    callable->phase = CALLABLE_SEMANTICS;
}


static void semantics(TbSymbolDwarfCallable_t *callable)
{
    CallableWork_t *work = callable->active;
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(work->semantics, 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status != TB_SYMBOL_SEMANTIC_READY) {
        callable->failure.semantics = tb_symbol_dwarf_semantics_failure(work->semantics);
        TbSymbolDwarfCallableStatus_e outcome = TB_SYMBOL_DWARF_CALLABLE_INVALID;
        switch (status) {
        case TB_SYMBOL_SEMANTIC_DEPENDENCY: outcome = TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY; break;
        case TB_SYMBOL_SEMANTIC_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED; break;
        case TB_SYMBOL_SEMANTIC_CONFLICT: outcome = TB_SYMBOL_DWARF_CALLABLE_CONFLICT; break;
        case TB_SYMBOL_SEMANTIC_MALFORMED: outcome = TB_SYMBOL_DWARF_CALLABLE_MALFORMED; break;
        case TB_SYMBOL_SEMANTIC_RESOURCE: outcome = TB_SYMBOL_DWARF_CALLABLE_RESOURCE; break;
        default: break;
        }
        fail(callable, outcome, TB_SYMBOL_DWARF_CALLABLE_SEMANTICS);
        return;
    }
    if (work->need.kind == TB_SYMBOL_CALLABLE_TYPE) {
        TbSymbolDwarfTypeRequest_t request = callable->request.type;
        request.names.semantics = work->semantics;
        work->type = tb_symbol_dwarf_type_create(request, callable->construction);
        if (!work->type) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
            return;
        }
        callable->phase = CALLABLE_TYPE;
    } else {
        TbSymbolDwarfReferencesRequest_t request = {
            .sources           = callable->request.type.names.sources,
            .semantics         = work->semantics,
            .associations      = callable->request.type.associations,
            .association_count = callable->request.type.association_count,
            .field             = work->need.field
        };
        work->references = tb_symbol_dwarf_references_create(request, callable->construction);
        if (!work->references) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_ALLOCATION);
            return;
        }
        callable->phase = CALLABLE_REFERENCES;
    }
}


static void references(TbSymbolDwarfCallable_t *callable)
{
    CallableWork_t *work = callable->active;
    TbSymbolDwarfReferencesStatus_e status = tb_symbol_dwarf_references_step(work->references, 256);
    if (status == TB_SYMBOL_DWARF_REFERENCES_PENDING)
        return;
    if (status != TB_SYMBOL_DWARF_REFERENCES_FOUND && status != TB_SYMBOL_DWARF_REFERENCES_ABSENT) {
        callable->failure.references = tb_symbol_dwarf_references_failure(work->references);
        TbSymbolDwarfCallableStatus_e outcome = TB_SYMBOL_DWARF_CALLABLE_INVALID;
        switch (status) {
        case TB_SYMBOL_DWARF_REFERENCES_CONFLICT: outcome = TB_SYMBOL_DWARF_CALLABLE_CONFLICT; break;
        case TB_SYMBOL_DWARF_REFERENCES_DEPENDENCY: outcome = TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY; break;
        case TB_SYMBOL_DWARF_REFERENCES_UNSUPPORTED: outcome = TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED; break;
        case TB_SYMBOL_DWARF_REFERENCES_MALFORMED: outcome = TB_SYMBOL_DWARF_CALLABLE_MALFORMED; break;
        case TB_SYMBOL_DWARF_REFERENCES_RESOURCE: outcome = TB_SYMBOL_DWARF_CALLABLE_RESOURCE; break;
        default: break;
        }
        fail(callable, outcome, TB_SYMBOL_DWARF_CALLABLE_REFERENCES);
        return;
    }
    TbSymbolInheritedReferenceView_t view;
    if (!tb_symbol_dwarf_references_view(work->references, &view)) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_REFERENCES);
        return;
    }
    recipe_status(callable, tb_symbol_callable_references(&callable->recipe, work->need.record,
        status == TB_SYMBOL_DWARF_REFERENCES_FOUND ? TB_SYMBOL_INHERITED_REFERENCE_FOUND :
            TB_SYMBOL_INHERITED_REFERENCE_ABSENT, &view));
    if (callable->phase != CALLABLE_RENDER)
        callable->phase = CALLABLE_RECIPE;
}


static void flag(TbSymbolDwarfCallable_t *callable)
{
    CallableWork_t *work = callable->active;
    TbSymbolInheritedFlagStatus_e status = tb_symbol_inherited_flag_step(&work->flag, 256);
    if (status == TB_SYMBOL_FLAG_PENDING)
        return;
    if (status == TB_SYMBOL_FLAG_SOURCE) {
        TbSymbolInheritNeed_t need;
        if (!tb_symbol_inherited_flag_need(&work->flag, &need)) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_FLAG);
            return;
        }
        start_lookup(callable, need.record, CALLABLE_FLAG_LOOKUP);
        return;
    }
    TbSymbolInheritedFlagView_t view;
    bool available = tb_symbol_inherited_flag_view(&work->flag, &view);
    if (!available)
        (void)tb_symbol_inherited_flag_failure(&work->flag, &callable->failure.flag);
    recipe_status(callable, tb_symbol_callable_flag(&callable->recipe, work->need.record, status,
        available ? &view : NULL));
    if (callable->phase != CALLABLE_RENDER)
        callable->phase = CALLABLE_RECIPE;
}


static void type(TbSymbolDwarfCallable_t *callable, size_t max_bytes, bool *advanced)
{
    CallableWork_t *work = callable->active;
    uint64_t before = tb_symbol_dwarf_type_progress(work->type);
    TbSymbolDwarfTypeStatus_e status = tb_symbol_dwarf_type_step(work->type, max_bytes);
    *advanced = before != tb_symbol_dwarf_type_progress(work->type);
    if (status == TB_SYMBOL_DWARF_TYPE_PENDING)
        return;
    TbSymbolTypeRecipeStatus_e native = TB_SYMBOL_TYPE_INVALID;
    switch (status) {
    case TB_SYMBOL_DWARF_TYPE_READY: native = TB_SYMBOL_TYPE_READY; break;
    case TB_SYMBOL_DWARF_TYPE_PARTIAL: native = TB_SYMBOL_TYPE_PARTIAL; break;
    case TB_SYMBOL_DWARF_TYPE_UNSUPPORTED: native = TB_SYMBOL_TYPE_UNSUPPORTED; break;
    case TB_SYMBOL_DWARF_TYPE_CONFLICT: native = TB_SYMBOL_TYPE_CONFLICT; break;
    case TB_SYMBOL_DWARF_TYPE_DEPENDENCY: native = TB_SYMBOL_TYPE_DEPENDENCY; break;
    case TB_SYMBOL_DWARF_TYPE_MALFORMED: native = TB_SYMBOL_TYPE_MALFORMED; break;
    case TB_SYMBOL_DWARF_TYPE_RESOURCE: native = TB_SYMBOL_TYPE_RESOURCE; break;
    case TB_SYMBOL_DWARF_TYPE_OPERATIONAL: native = TB_SYMBOL_TYPE_OPERATIONAL; break;
    default: break;
    }
    TbSymbolDwarfTypeView_t view;
    bool available = tb_symbol_dwarf_type_view(work->type, &view);
    callable->failure.type = tb_symbol_dwarf_type_failure(work->type);
    recipe_status(callable, tb_symbol_callable_type(&callable->recipe, work->need.record, native,
        available ? &view.recipe : NULL));
    if (callable->phase != CALLABLE_RENDER)
        callable->phase = CALLABLE_RECIPE;
}


static void recipe(TbSymbolDwarfCallable_t *callable)
{
    TbSymbolCallableStatus_e status = tb_symbol_callable_step(&callable->recipe, 256);
    TbSymbolCallableNeed_t need;
    if (tb_symbol_callable_need(&callable->recipe, &need))
        begin_work(callable, need);
    else
        recipe_status(callable, status);
}


static void literal(SignatureCursor_t *cursor, const char *text)
{
    cursor->token = (TbSymbolMatchText_t) {
        .data  = (const unsigned char *)text,
        .bytes = strlen(text)
    };
}


static void begin_type(TbSymbolDwarfCallable_t *callable, const TbSymbolCallableType_t *type,
    bool result, RenderPhase_e after)
{
    SignatureCursor_t *cursor = &callable->render;
    cursor->type           = type;
    cursor->result_started = result;
    cursor->after_type     = after;
    cursor->work           = callable->work;
    cursor->node           = 0;
    cursor->closing        = 0;
    cursor->phase          = RENDER_TYPE_FIND;

    if (type->absent) {
        literal(cursor, result ? "no_recorded_return_type" : "missing_type");
        cursor->phase = after;
    } else if (!type->recipe_available || !type->recipe.complete || type->alternatives) {
        literal(cursor, "partial_type");
        cursor->phase = after;
    }
}


static void find_type(TbSymbolDwarfCallable_t *callable)
{
    SignatureCursor_t *cursor = &callable->render;
    if (!cursor->work) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
        return;
    }
    CallableWork_t *work = cursor->work;
    cursor->work = work->next;
    if (work->need.kind == TB_SYMBOL_CALLABLE_TYPE &&
        same_record(work->need.record, cursor->type->recipe.selected)) {
        if (!tb_symbol_dwarf_type_view(work->type, &cursor->type_view) ||
            !cursor->type_view.leaf_available || !cursor->type_view.leaf.qualified.available ||
            !cursor->type_view.recipe.count || !cursor->type_view.recipe.complete) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
            return;
        }
        cursor->phase = RENDER_TYPE_NODE;
    }
}


static void type_node(TbSymbolDwarfCallable_t *callable)
{
    SignatureCursor_t *cursor = &callable->render;
    const TbSymbolTypeRecipeView_t *recipe_view = &cursor->type_view.recipe;
    if (cursor->node >= recipe_view->count) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
        return;
    }
    TbSymbolTypeRecipeKind_e kind = recipe_view->nodes[cursor->node++].kind;
    if (kind <= TB_SYMBOL_TYPE_ENUM) {
        if (cursor->node != recipe_view->count) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
            return;
        }
        cursor->token = cursor->type_view.leaf.qualified.text;
        cursor->phase = RENDER_TYPE_CLOSE;
        return;
    }
    switch (kind) {
    case TB_SYMBOL_TYPE_POINTER: literal(cursor, "pointer("); break;
    case TB_SYMBOL_TYPE_LVALUE_REFERENCE: literal(cursor, "lvalue_reference("); break;
    case TB_SYMBOL_TYPE_RVALUE_REFERENCE: literal(cursor, "rvalue_reference("); break;
    case TB_SYMBOL_TYPE_CONST: literal(cursor, "const("); break;
    case TB_SYMBOL_TYPE_VOLATILE: literal(cursor, "volatile("); break;
    case TB_SYMBOL_TYPE_RESTRICT: literal(cursor, "restrict("); break;
    default:
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
        return;
    }
    ++cursor->closing;
}


static void next_token(TbSymbolDwarfCallable_t *callable)
{
    SignatureCursor_t *cursor = &callable->render;
    const TbSymbolCallableView_t *view = &callable->view.recipe;

    switch (cursor->phase) {
    case RENDER_NAME:
        cursor->token = callable->view.names.qualified.text;
        cursor->phase = RENDER_OPEN;
        break;
    case RENDER_OPEN:
        literal(cursor, "(");
        cursor->phase = RENDER_PARAMETER;
        break;
    case RENDER_PARAMETER:
        if (!view->children_available) {
            literal(cursor, "unavailable_parameters");
            cursor->phase = RENDER_RESULT;
        } else if (cursor->parameter == view->parameter_count) {
            cursor->phase = RENDER_RESULT;
        } else if (cursor->parameter && !cursor->separator) {
            literal(cursor, ", ");
            cursor->separator = true;
        } else {
            const TbSymbolCallableParameter_t *parameter = &view->parameters[cursor->parameter];
            if (parameter->kind == TB_SYMBOL_CALLABLE_VARIADIC) {
                literal(cursor, "unspecified");
                ++cursor->parameter;
                cursor->separator = false;
            } else {
                literal(cursor, parameter->kind == TB_SYMBOL_CALLABLE_OBJECT_PARAMETER ? "object(" :
                    parameter->kind == TB_SYMBOL_CALLABLE_ARTIFICIAL_ARGUMENT ? "artificial(" : "explicit(");
                cursor->phase = RENDER_LABEL;
            }
        }
        break;
    case RENDER_LABEL:
        begin_type(callable, &view->parameters[cursor->parameter].type, false, RENDER_PARAMETER_CLOSE);
        break;
    case RENDER_TYPE_FIND: find_type(callable); break;
    case RENDER_TYPE_NODE: type_node(callable); break;
    case RENDER_TYPE_CLOSE:
        if (cursor->closing) {
            --cursor->closing;
            literal(cursor, ")");
        } else {
            cursor->phase = cursor->after_type;
        }
        break;
    case RENDER_PARAMETER_CLOSE:
        literal(cursor, ")");
        ++cursor->parameter;
        cursor->separator = false;
        cursor->phase = RENDER_PARAMETER;
        break;
    case RENDER_RESULT:
        literal(cursor, ") -> ");
        cursor->phase = RENDER_MEMBER;
        cursor->result_started = false;
        break;
    case RENDER_MEMBER:
        if (!cursor->result_started) {
            begin_type(callable, &view->result, true, RENDER_MEMBER);
        } else {
            literal(cursor, "; member=");
            cursor->phase = RENDER_MEMBER_VALUE;
        }
        break;
    case RENDER_MEMBER_VALUE:
        literal(cursor, view->member == TB_SYMBOL_CALLABLE_ORDINARY ? "ordinary" :
            view->member == TB_SYMBOL_CALLABLE_STATIC_MEMBER ? "static" :
            view->member == TB_SYMBOL_CALLABLE_INSTANCE_MEMBER ? "instance" : "unavailable");
        cursor->phase = view->member == TB_SYMBOL_CALLABLE_INSTANCE_MEMBER ? RENDER_CV : RENDER_PARTIAL;
        break;
    case RENDER_CV:
        literal(cursor, "; cv=");
        cursor->phase = RENDER_CV_VALUE;
        break;
    case RENDER_CV_VALUE:
        literal(cursor, !view->method_cv_available ? "unavailable" :
            view->method_const && view->method_volatile ? "const volatile" :
            view->method_const ? "const" : view->method_volatile ? "volatile" : "none");
        cursor->phase = RENDER_REF;
        break;
    case RENDER_REF:
        literal(cursor, "; ref=");
        cursor->phase = RENDER_REF_VALUE;
        break;
    case RENDER_REF_VALUE:
        literal(cursor, !view->ref_qualifier_available ? "unavailable" :
            view->reference.value ? "lvalue" : view->rvalue_reference.value ? "rvalue" : "none");
        cursor->phase = RENDER_PARTIAL;
        break;
    case RENDER_PARTIAL:
        if (view->reasons)
            literal(cursor, " [partial]");
        cursor->phase = RENDER_DONE;
        break;
    case RENDER_DONE: break;
    }
}


static void render(TbSymbolDwarfCallable_t *callable, size_t max_bytes)
{
    SignatureCursor_t *cursor = &callable->render;
    if (cursor->token.bytes) {
        if (!callable->copying) {
            if (cursor->token.bytes > callable->request.signature_bytes - callable->signature_bytes) {
                fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
                return;
            }
            callable->signature_bytes += cursor->token.bytes;
            cursor->token = (TbSymbolMatchText_t) {0};
        } else {
            if (cursor->copied > cursor->token.bytes ||
                callable->signature_used > callable->signature_bytes ||
                cursor->token.bytes - cursor->copied > callable->signature_bytes - callable->signature_used) {
                fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
                return;
            }
            size_t bytes = cursor->token.bytes - cursor->copied;
            if (bytes > max_bytes)
                bytes = max_bytes;
            memcpy(callable->signature + callable->signature_used,
                cursor->token.data + cursor->copied, bytes);
            callable->signature_used += bytes;
            cursor->copied += bytes;
            if (cursor->copied == cursor->token.bytes) {
                cursor->copied = 0;
                cursor->token = (TbSymbolMatchText_t) {0};
            }
        }
        return;
    }
    if (cursor->phase != RENDER_DONE) {
        next_token(callable);
        return;
    }
    if (!callable->copying) {
        size_t bytes = callable->signature_bytes;
        if (!bytes || !tb_symbol_budget_reserve(callable->construction, bytes)) {
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
            return;
        }
        callable->signature = malloc(bytes);
        if (!callable->signature) {
            (void)tb_symbol_budget_release(callable->construction, bytes);
            fail(callable, TB_SYMBOL_DWARF_CALLABLE_RESOURCE, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
            return;
        }
        callable->copying = true;
        callable->render = (SignatureCursor_t) {0};
        return;
    }
    if (callable->signature_used != callable->signature_bytes) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_SIGNATURE);
        return;
    }
    callable->view.signature = (TbSymbolIndexText_t) {
        .text = {
            .data  = callable->signature,
            .bytes = callable->signature_bytes
        },
        .available = true
    };
    callable->status = callable->view.recipe.reasons ? TB_SYMBOL_DWARF_CALLABLE_PARTIAL :
        TB_SYMBOL_DWARF_CALLABLE_READY;
}


TbSymbolDwarfCallableStatus_e tb_symbol_dwarf_callable_step(TbSymbolDwarfCallable_t *callable,
    size_t max_bytes)
{
    if (!callable || callable->retiring || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_DWARF_CALLABLE_INVALID;
    if (!dependencies(callable)) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY, TB_SYMBOL_DWARF_CALLABLE_RECIPE);
        return callable->status;
    }
    if (callable->status != TB_SYMBOL_DWARF_CALLABLE_PENDING)
        return callable->status;
    if (callable->progress == UINT64_MAX) {
        fail(callable, TB_SYMBOL_DWARF_CALLABLE_INVALID, TB_SYMBOL_DWARF_CALLABLE_PROGRESS);
        return callable->status;
    }
    bool advanced = true;
    switch (callable->phase) {
    case CALLABLE_PARAMETERS: parameters(callable); break;
    case CALLABLE_NAMES: names(callable, max_bytes, &advanced); break;
    case CALLABLE_LANGUAGE_LOOKUP:
    case CALLABLE_FLAG_LOOKUP: lookup(callable); break;
    case CALLABLE_LANGUAGE: language(callable); break;
    case CALLABLE_RECIPE: recipe(callable); break;
    case CALLABLE_SEMANTICS: semantics(callable); break;
    case CALLABLE_REFERENCES: references(callable); break;
    case CALLABLE_FLAG: flag(callable); break;
    case CALLABLE_TYPE: type(callable, max_bytes, &advanced); break;
    case CALLABLE_RENDER: render(callable, max_bytes); break;
    }
    if (advanced)
        ++callable->progress;

    return callable->status;
}


bool tb_symbol_dwarf_callable_view(const TbSymbolDwarfCallable_t *callable,
    TbSymbolDwarfCallableView_t *view)
{
    if (!callable || !view || callable->retiring || !dependencies(callable) ||
        (callable->status != TB_SYMBOL_DWARF_CALLABLE_READY &&
         callable->status != TB_SYMBOL_DWARF_CALLABLE_PARTIAL)) {
        return false;
    }
    *view = callable->view;

    return true;
}


TbSymbolDwarfCallableFailure_t tb_symbol_dwarf_callable_failure(const TbSymbolDwarfCallable_t *callable)
{
    return callable ? callable->failure : (TbSymbolDwarfCallableFailure_t) {0};
}


bool tb_symbol_dwarf_callable_cancel(TbSymbolDwarfCallable_t *callable)
{
    if (!callable || callable->retiring || callable->status != TB_SYMBOL_DWARF_CALLABLE_PENDING)
        return false;
    callable->status = TB_SYMBOL_DWARF_CALLABLE_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_callable_progress(const TbSymbolDwarfCallable_t *callable)
{
    return callable ? callable->progress : 0;
}


bool tb_symbol_dwarf_callable_discard(TbSymbolDwarfCallable_t *callable)
{
    if (!callable)
        return true;
    if (!callable->retiring) {
        callable->retiring = true;
        tb_symbol_callable_discard(&callable->recipe);
        return false;
    }
    if (callable->work) {
        CallableWork_t *work = callable->work;
        if (work->type) {
            if (tb_symbol_dwarf_type_discard(work->type))
                work->type = NULL;
        } else if (work->references) {
            tb_symbol_dwarf_references_destroy(work->references);
            work->references = NULL;
        } else if (work->semantics) {
            if (tb_symbol_dwarf_semantics_discard(work->semantics))
                work->semantics = NULL;
        } else {
            callable->work = work->next;
            size_t bytes = work->allocation + sizeof(*work);
            free(work->slots);
            free(work);
            (void)tb_symbol_budget_release(callable->construction, bytes);
        }
        return false;
    }
    if (callable->names) {
        if (tb_symbol_dwarf_names_discard(callable->names))
            callable->names = NULL;
        return false;
    }
    if (callable->parameters) {
        if (tb_symbol_dwarf_parameters_discard(callable->parameters))
            callable->parameters = NULL;
        return false;
    }
    size_t bytes = sizeof(*callable) + callable->arena_bytes;
    if (callable->signature)
        bytes += callable->signature_bytes;
    free(callable->signature);
    free(callable->arena);
    (void)tb_symbol_budget_release(callable->construction, bytes);
    free(callable);

    return true;
}
