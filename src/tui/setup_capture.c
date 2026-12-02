#include "tui/setup_capture.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct tb_setup_capture {
    TbSetup_t      *current;
    TbSetup_t      *saved;
    TbSetup_t      *next;
    TbSetupBreak_t *retained;
    size_t          retained_count;
    size_t          native_omissions;
    size_t          memory_omissions;
    size_t          breakpoint_omissions;
    uint64_t        panes[TB_MAX_PANES];
    uint64_t        watches[TB_SETUP_WATCHES];
    uint64_t        breaks[TB_SETUP_BREAKS];
};

TbSetupCapture_t *tb_setup_capture_create(const TbSetup_t *saved)
{
    TbSetupCapture_t *c = calloc(1, sizeof(*c));
    if (!c)
        return NULL;

    c->next = calloc(1, sizeof(*c->next));
    if (saved) {
        c->saved = malloc(sizeof(*c->saved));
        if (c->saved)
            *c->saved = *saved;
    }
    if (!c->next || (saved && !c->saved)) {
        tb_setup_capture_destroy(c);
        return NULL;
    }

    return c;
}


void tb_setup_capture_destroy(TbSetupCapture_t *c)
{
    if (!c)
        return;

    free(c->current);
    free(c->saved);
    free(c->next);

    free(c->retained);
    free(c);
}


size_t tb_setup_capture_native_omissions(const TbSetupCapture_t *capture)
{
    return capture ? capture->native_omissions : 0;
}


size_t tb_setup_capture_breakpoint_omissions(const TbSetupCapture_t *capture)
{
    return capture ? capture->breakpoint_omissions : 0;
}


size_t tb_setup_capture_memory_omissions(const TbSetupCapture_t *capture)
{
    return capture ? capture->memory_omissions : 0;
}


const TbSetup_t *tb_setup_capture_current(const TbSetupCapture_t *c)
{
    return c ? c->current : NULL;
}


bool tb_setup_capture_dirty(const TbSetupCapture_t *c)
{
    return c && c->current && !tb_setup_equal(c->current, c->saved);
}


bool tb_setup_capture_saved(TbSetupCapture_t *c)
{
    if (!c || !c->current)
        return false;

    if (!c->saved) {
        c->saved = malloc(sizeof(*c->saved));
        if (!c->saved)
            return false;
    }
    *c->saved = *c->current;

    return true;
}


bool tb_setup_capture_baseline(TbSetupCapture_t *c, const TbSetup_t *saved)
{
    if (!c || (!saved && !c->current))
        return false;

    if (!c->saved) {
        c->saved = malloc(sizeof(*c->saved));
        if (!c->saved)
            return false;
    }
    *c->saved = saved ? *saved : *c->current;

    return true;
}


static uint64_t allocate_id(TbSetup_t *s)
{
    return s->next_id < INT64_MAX ? s->next_id++ : 0;
}


static size_t key_index(const uint64_t *keys, size_t count, uint64_t key)
{
    size_t i = 0;
    while (i < count && keys[i] != key)
        ++i;

    return i;
}


bool tb_setup_capture_update(TbSetupCapture_t *c, const TbLayout_t *layout, const TbDemo_t *workspace,
                             const TbCode_t *code, const TbMemory_t *memory, const TbVariables_t *variables,
                             const TbBreakpoints_t *breakpoints, const char *const expressions[TB_MAX_PANES])
{
    if (!c)
        return false;

    TbSetup_t       *s   = c->next;
    const TbSetup_t *old = c->current ? c->current : c->saved;

    memset(s, 0, sizeof(*s));
    s->next_id = old ? old->next_id : 1;
    if (c->saved && c->saved->next_id > s->next_id)
        s->next_id = c->saved->next_id;
    memcpy(s->columns, layout->columns, sizeof(s->columns));
    s->row_ratio = layout->row_ratio;
    memcpy(s->roots, layout->roots, sizeof(s->roots));

    uint64_t pane_keys[TB_MAX_PANES]      = {0};
    uint64_t watch_keys[TB_SETUP_WATCHES] = {0};
    uint64_t break_keys[TB_SETUP_BREAKS]  = {0};

    for (size_t i = 0; i < TB_SETUP_NODES; ++i) {
        const TbLayoutNode_t *n = &layout->nodes[i];
        if (!n->used)
            continue;

        s->nodes[i] = (TbSetupNode_t) {
            true,
            n->pane,
            n->pane < 0 ? n->first : -1,
            n->pane < 0 ? n->second : -1,
            n->pane < 0 ? n->ratio : 0,
            n->pane < 0 ? (int)n->direction : 0
        };
    }

    size_t memory_omissions = 0;
    for (int i = 0; i < TB_MAX_PANES; ++i) {
        if (!tb_layout_has_pane(layout, i))
            continue;

        TbSetupPane_t      *p    = &s->panes[i];
        const TbDemoPane_t *view = &workspace->panes[i];

        const TbSetupPane_t *previous =
            old && old->panes[i].used && (!c->current || c->panes[i] == layout->identities[i])
                ? &old->panes[i]
                : NULL;
        p->used      = true;
        p->id        = previous ? previous->id : allocate_id(s);
        pane_keys[i] = layout->identities[i];
        p->tab_count = view->count;
        if (view->count < 1 || view->count > TB_SETUP_VIEWS || view->active < 0 ||
            view->active >= view->count) {
            return false;
        }
        for (int j = 0; j < view->count; ++j)
            p->tabs[j] = (int)view->tabs[j];
        p->selected     = (int)view->tabs[view->active];
        p->source_count = tb_code_tab_count(code, i) - 1;
        if (p->source_count >= TB_SETUP_SOURCES)
            return false;

        for (size_t j = 0; j < p->source_count; ++j) {
            const TbCodeFile_t *file = tb_code_tab_file(code, i, j + 1);
            if (!file)
                return false;

            TbSetupSource_t *f = &p->sources[j];
            memcpy(f->file, file->file, sizeof(f->file));
            memcpy(f->full, file->full, sizeof(f->full));
            for (size_t k = 0; previous && k < previous->source_count; ++k) {
                if (strcmp(f->file, previous->sources[k].file) == 0 &&
                    strcmp(f->full, previous->sources[k].full) == 0) {
                    f->id = previous->sources[k].id;
                    break;
                }
            }
            if (!f->id)
                f->id = allocate_id(s);
            if (tb_code_tab_active(code, i) == j + 1)
                p->source_selected = f->id;
        }
        const TbMemoryView_t *m = tb_memory_view(memory, i);
        if (!m || !expressions[i] || strlen(expressions[i]) >= sizeof(p->memory_expression))
            return false;

        TbMemoryDraft_t draft;
        if (tb_memory_draft(memory, i, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE) {
            ++memory_omissions;
            p->memory_expression[0] = 0;
        } else {
            memcpy(p->memory_expression, expressions[i], strlen(expressions[i]) + 1);
        }
        p->memory_bytes = m->length;
        p->memory_group = m->grouping;
    }

    size_t definitions = tb_variables_definitions(variables);
    size_t native_omissions = 0;
    if (definitions > TB_SETUP_WATCHES)
        return false;

    for (size_t i = 0; i < definitions; ++i) {
        TbWatchDefinition_t w;
        if (!tb_variables_definition(variables, i, &w))
            return false;
        if (w.kind == TB_WATCH_NATIVE) {
            ++native_omissions;
            continue;
        }
        if (w.kind != TB_WATCH_EXPRESSION)
            return false;

        size_t index = s->watch_count++;
        size_t prior = c->current ? key_index(c->watches, c->current->watch_count, w.identity) : 0;
        s->watches[index].id =
            c->current && prior < c->current->watch_count ? c->current->watches[prior].id : allocate_id(s);
        memcpy(s->watches[index].expression, w.expression, sizeof(w.expression));
        s->watches[index].format = (int)w.format;
        watch_keys[index]        = w.identity;
    }

    s->break_count = tb_break_definition_count(breakpoints);
    if (s->break_count + c->retained_count > TB_SETUP_BREAKS)
        return false;

    for (size_t i = 0; i < s->break_count; ++i) {
        const TbBreakDefinition_t *b = tb_break_definition(breakpoints, i);
        TbSetupBreak_t            *d = &s->breaks[i];
        if (!b)
            return false;

        size_t prior = c->current ? key_index(c->breaks, c->current->break_count, b->identity) : 0;
        d->id = c->current && prior < c->current->break_count ? c->current->breaks[prior].id : allocate_id(s);
        memcpy(d->location, b->location, sizeof(d->location));
        memcpy(d->source, b->source, sizeof(d->source));
        memcpy(d->condition, b->condition, sizeof(d->condition));
        d->mapping    = b->mapping;
        d->line       = b->line;
        d->ignore     = b->ignore;
        d->enabled    = b->enabled;
        d->ignore_set = b->ignore_set;
        d->hardware   = b->hardware;
        break_keys[i] = b->identity;
    }

    for (size_t i = 0; i < c->retained_count; ++i)
        s->breaks[s->break_count++] = c->retained[i];

    /* Keep prior definition order while installed and retained entries merge. */
    if (old) {
        size_t destination = 0;
        for (size_t i = 0; i < old->break_count; ++i) {
            for (size_t j = destination; j < s->break_count; ++j) {
                if (s->breaks[j].id != old->breaks[i].id)
                    continue;

                TbSetupBreak_t entry = s->breaks[j];
                uint64_t       key   = break_keys[j];
                memmove(&s->breaks[destination + 1], &s->breaks[destination],
                        (j - destination) * sizeof(entry));
                memmove(&break_keys[destination + 1], &break_keys[destination],
                        (j - destination) * sizeof(key));
                s->breaks[destination]    = entry;
                break_keys[destination++] = key;
                break;
            }
        }
    }
    if (!tb_setup_valid(s))
        return false;

    /* Allocate both work buffers before publishing the first draft. */
    if (!c->current) {
        c->current = malloc(sizeof(*c->current));
        if (!c->current)
            return false;
    }

    TbSetup_t *swap = c->current;
    c->current = c->next;
    c->next    = swap;

    memcpy(c->panes, pane_keys, sizeof(c->panes));
    memcpy(c->watches, watch_keys, sizeof(c->watches));
    c->native_omissions = native_omissions;
    c->memory_omissions = memory_omissions;
    c->breakpoint_omissions = tb_break_native_omissions(breakpoints);
    memcpy(c->breaks, break_keys, sizeof(c->breaks));

    return c->saved || tb_setup_capture_saved(c);
}


size_t tb_setup_capture_retained(const TbSetupCapture_t *c)
{
    return c ? c->retained_count : 0;
}


const TbSetupBreak_t *tb_setup_capture_retained_break(const TbSetupCapture_t *c, size_t i)
{
    return c && i < c->retained_count ? &c->retained[i] : NULL;
}


bool tb_setup_capture_remove_break(TbSetupCapture_t *c, uint64_t identity)
{
    if (!c)
        return false;

    for (size_t i = 0; i < c->retained_count; ++i) {
        if (c->retained[i].id != identity)
            continue;

        memmove(&c->retained[i], &c->retained[i + 1], (c->retained_count - i - 1) * sizeof(c->retained[0]));
        --c->retained_count;
        return true;
    }

    return false;
}


static int root_first(const TbSetup_t *s, int node)
{
    while (s->nodes[node].pane < 0)
        node = s->nodes[node].first;

    return s->nodes[node].pane;
}


bool tb_setup_capture_restore(TbSetupCapture_t *c, const TbSetup_t *s, TbLayout_t *layout,
                              TbDemo_t *workspace, TbCode_t *code, TbMemory_t *memory,
                              TbVariables_t *variables)
{
    if (!c || !tb_setup_valid(s) || tb_variables_definitions(variables))
        return false;

    TbSetupBreak_t *retained = s->break_count ? malloc(s->break_count * sizeof(*retained)) : NULL;
    if (s->break_count && !retained)
        return false;

    if (!c->current) {
        c->current = malloc(sizeof(*c->current));
        if (!c->current) {
            free(retained);
            return false;
        }
    }
    if (retained)
        memcpy(retained, s->breaks, s->break_count * sizeof(*retained));

    free(c->retained);
    c->retained       = retained;
    c->retained_count = s->break_count;
    c->native_omissions = 0;
    c->memory_omissions = 0;
    c->breakpoint_omissions = 0;
    *c->current       = *s;
    memset(c->breaks, 0, sizeof(c->breaks));
    memset(c->watches, 0, sizeof(c->watches));

    bool overlays = layout->overlays;
    tb_layout_init(layout);
    layout->overlays = overlays;
    tb_demo_init(workspace);
    memset(layout->nodes, 0, sizeof(layout->nodes));
    memcpy(layout->roots, s->roots, sizeof(layout->roots));
    memcpy(layout->columns, s->columns, sizeof(layout->columns));
    layout->row_ratio = s->row_ratio;
    layout->count     = 0;

    for (size_t i = 0; i < TB_SETUP_NODES; ++i) {
        const TbSetupNode_t *n = &s->nodes[i];
        if (!n->used)
            continue;

        layout->nodes[i] = (TbLayoutNode_t) {
            true,
            n->pane,
            n->first,
            n->second,
            n->ratio,
            (TbSplit_e)n->direction
        };
    }

    for (int i = 0; i < TB_MAX_PANES; ++i) {
        const TbSetupPane_t *p = &s->panes[i];
        if (!p->used) {
            c->panes[i] = 0;
            continue;
        }
        layout->identities[i]          = ++layout->serial;
        c->panes[i]                    = layout->identities[i];
        layout->order[layout->count++] = i;

        TbDemoPane_t *view = &workspace->panes[i];
        memset(view, 0, sizeof(*view));
        view->count = p->tab_count;
        for (int j = 0; j < p->tab_count; ++j) {
            view->tabs[j] = (TbView_e)p->tabs[j];
            if (p->tabs[j] == p->selected)
                view->active = j;
        }
        tb_code_clear(code, i);
        size_t selected = 0;
        for (size_t j = 0; j < p->source_count; ++j) {
            TbCodeFile_t file;
            memcpy(file.file, p->sources[j].file, sizeof(file.file));
            memcpy(file.full, p->sources[j].full, sizeof(file.full));
            if (!tb_code_tab_restore(code, i, &file))
                return false;

            if (p->source_selected == p->sources[j].id)
                selected = j + 1;
        }
        (void)tb_code_tab_select(code, i, selected);
        if (!tb_memory_definition(memory, i, p->memory_bytes, p->memory_group))
            return false;
    }

    for (int i = 0; i < TB_DEFAULT_PANES; ++i)
        layout->root_focus[i] = root_first(s, s->roots[i]);

    workspace->pane = layout->primary_focus = layout->root_focus[0];

    for (size_t i = 0; i < s->watch_count; ++i) {
        if (!tb_variables_restore_watch(variables, s->watches[i].expression,
                                        (TbVariableFormat_e)s->watches[i].format)) {
            return false;
        }
        TbWatchDefinition_t definition;
        if (!tb_variables_definition(variables, i, &definition))
            return false;

        c->watches[i] = definition.identity;
    }

    return true;
}


// setup-local and model-local identities belong to separate namespaces.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bool tb_setup_capture_adopt_break(TbSetupCapture_t *c, uint64_t id, uint64_t model)
{
    if (!c || !c->current || !model)
        return false;

    for (size_t i = 0; i < c->current->break_count; ++i) {
        if (c->current->breaks[i].id == id) {
            c->breaks[i] = model;
            return tb_setup_capture_remove_break(c, id);
        }
    }

    return false;
}


uint64_t tb_setup_capture_import_break(TbSetupCapture_t *c, const TbBreakDefinition_t *d)
{
    if (!c || !c->current || c->current->break_count >= TB_SETUP_BREAKS || !d)
        return 0;

    TbSetupBreak_t *retained = realloc(c->retained, (c->retained_count + 1) * sizeof(*retained));
    if (!retained)
        return 0;

    c->retained = retained;

    TbSetupBreak_t entry = {
        .id         = allocate_id(c->current),
        .mapping    = d->mapping,
        .line       = d->line,
        .ignore     = d->ignore,
        .enabled    = d->enabled,
        .ignore_set = d->ignore_set,
        .hardware   = d->hardware
    };

    memcpy(entry.location, d->location, sizeof(entry.location));
    memcpy(entry.source, d->source, sizeof(entry.source));
    memcpy(entry.condition, d->condition, sizeof(entry.condition));
    if (!entry.id)
        return 0;

    c->retained[c->retained_count++]              = entry;
    c->current->breaks[c->current->break_count++] = entry;

    return entry.id;
}
