#include "tui/setup_capture.h"
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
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

    uint64_t                native_models[TB_SETUP_NATIVE];
    uint64_t                associated_ids[TB_SETUP_NATIVE];
    TbSymbolPreparedFact_t *associated[TB_SETUP_NATIVE];
    char                    native_error[256];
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

    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i)
        tb_symbol_prepared_release(c->associated[i]);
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
    if (c->current) {
        s->native_count = old->native_count;
        memcpy(s->native, old->native, old->native_count * sizeof(s->native[0]));
    }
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
    tb_setup_capture_native_clear(c);
    memset(c->native_models, 0, sizeof(c->native_models));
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


static TbSetupNativeRecord_t saved_record(TbSymbolRecordId_t record)
{
    return (TbSetupNativeRecord_t) {
        .kind    = (uint64_t)record.kind,
        .section = record.section_index,
        .unit    = record.unit_offset,
        .offset  = record.record_offset
    };
}


bool tb_setup_native_selection(TbSymbolArtifacts_t *artifacts, TbSymbolPreparedFact_t *fact,
                                TbSetupNative_t *entry)
{
    TbSymbolPreparedView_t view;
    TbSymbolArtifactInfo_t info;
    unsigned char digest[TB_SHA256_DIGEST_BYTES];
    if (!entry || !tb_symbol_prepared_view(fact, &view) ||
        !tb_symbol_artifact_fingerprint(artifacts, view.capture, digest) ||
        !tb_symbol_artifact_info(artifacts, view.capture.context, &info) || !info.origin ||
        strlen(info.origin) >= sizeof(entry->origin) ||
        (view.location.path && strlen(view.location.path) >= sizeof(entry->location.path)) ||
        (view.location.source_record.kind &&
         view.location.source_record.content_id != view.location.record.content_id))
        return false;

    TbSymbolPrepareAction_e action = entry->kind == TB_SETUP_NATIVE_WATCH ? TB_SYMBOL_PREPARE_WATCH
        : entry->kind == TB_SETUP_NATIVE_MEMORY ? TB_SYMBOL_PREPARE_MEMORY
        : entry->kind == TB_SETUP_NATIVE_SOURCE ? TB_SYMBOL_PREPARE_SOURCE
        : TB_SYMBOL_PREPARE_BREAKPOINT;
    if (view.action != action)
        return false;

    TbSetupNative_t candidate = *entry;
    candidate.artifact_bytes = info.bytes;
    memcpy(candidate.origin, info.origin, strlen(info.origin) + 1);
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof(digest); ++i) {
        candidate.digest[2 * i] = hex[(unsigned)digest[i] >> 4U];
        candidate.digest[2 * i + 1] = hex[(unsigned)digest[i] & 15U];
    }
    candidate.digest[64] = 0;
    candidate.record = saved_record(view.location.record);
    candidate.source = saved_record(view.location.source_record);
    candidate.location = (TbSetupNativeLocation_t) {
        .kind       = (uint64_t)view.location.kind,
        .section    = view.location.section,
        .address    = view.location.address,
        .bytes      = view.location.bytes,
        .line       = view.location.line,
        .derivation = view.location.source_derivation,
        .row        = view.location.source_row,
        .operation  = view.location.operation_index
    };
    if (view.location.path)
        memcpy(candidate.location.path, view.location.path, strlen(view.location.path) + 1);
    if (!tb_setup_native_valid(&candidate))
        return false;

    *entry = candidate;
    return true;
}


bool tb_setup_native_matches(const TbSetupNative_t *entry, TbSymbolArtifacts_t *artifacts,
                              TbSymbolPreparedFact_t *fact)
{
    if (!tb_setup_native_valid(entry))
        return false;

    TbSetupNative_t candidate = *entry;
    if (!tb_setup_native_selection(artifacts, fact, &candidate))
        return false;

    return tb_setup_native_equal(entry, &candidate);
}


size_t tb_setup_capture_native_storage_bytes(void)
{
    /* Current/saved/candidate, two UI reviews and two temporary profile copies.
     * Reserve simultaneous replacement peaks, not just published definitions. */
    return 7 * (sizeof(((TbSetup_t *)0)->native) + sizeof(size_t)) +
           sizeof(((TbSetupCapture_t *)0)->native_models) +
           sizeof(((TbSetupCapture_t *)0)->associated_ids) +
           sizeof(((TbSetupCapture_t *)0)->associated) + sizeof(TbSetupNative_t) +
           sizeof(((TbSetupCapture_t *)0)->native_error);
}


size_t tb_setup_capture_native_count(const TbSetupCapture_t *capture)
{
    const TbSetup_t *setup = capture ? capture->current : NULL;
    return setup ? setup->native_count : 0;
}


const TbSetupNative_t *tb_setup_capture_native_entry(const TbSetupCapture_t *capture, size_t ordinal)
{
    return capture && capture->current && ordinal < capture->current->native_count
        ? &capture->current->native[ordinal] : NULL;
}


static size_t native_index(const TbSetup_t *setup, uint64_t identity)
{
    if (!setup)
        return TB_SETUP_NATIVE;
    for (size_t i = 0; i < setup->native_count; ++i) {
        if (setup->native[i].id == identity)
            return i;
    }
    return TB_SETUP_NATIVE;
}


TbSymbolPreparedFact_t *tb_setup_capture_native_fact(const TbSetupCapture_t *capture, uint64_t identity)
{
    if (!capture)
        return NULL;
    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
        TbSymbolPreparedView_t view;
        if (capture->associated_ids[i] == identity &&
            tb_symbol_prepared_view(capture->associated[i], &view) &&
            tb_symbol_prepared_retain(capture->associated[i]))
            return capture->associated[i];
    }
    return NULL;
}


bool tb_setup_capture_native_associate(TbSetupCapture_t *capture, const TbSetupNative_t *reviewed,
    TbSymbolArtifacts_t *artifacts, TbSymbolPreparedFact_t *fact)
{
    if (!capture || !reviewed)
        return false;
    size_t index = native_index(capture->current, reviewed->id);
    if (index == TB_SETUP_NATIVE)
        return false;

    bool equal = tb_setup_native_equal(&capture->current->native[index], reviewed);
    if (!equal || !tb_setup_native_matches(reviewed, artifacts, fact))
        return false;

    size_t slot = TB_SETUP_NATIVE;
    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
        if (capture->associated_ids[i] == reviewed->id) {
            slot = i;
            break;
        }
        if (!capture->associated_ids[i] && slot == TB_SETUP_NATIVE)
            slot = i;
    }
    if (slot == TB_SETUP_NATIVE || !tb_symbol_prepared_retain(fact))
        return false;

    tb_symbol_prepared_release(capture->associated[slot]);
    capture->associated[slot] = fact;
    capture->associated_ids[slot] = reviewed->id;
    return true;
}


bool tb_setup_capture_native_remove(TbSetupCapture_t *capture, uint64_t identity)
{
    size_t index = capture ? native_index(capture->current, identity) : TB_SETUP_NATIVE;
    if (index == TB_SETUP_NATIVE)
        return false;

    uint64_t group = capture->current->native[index].group;
    for (size_t i = capture->current->native_count; i > 0; --i) {
        size_t n = i - 1;
        const TbSetupNative_t *entry = &capture->current->native[n];
        if (entry->id != identity && (!group || entry->group != group))
            continue;
        for (size_t j = 0; j < TB_SETUP_NATIVE; ++j) {
            if (capture->associated_ids[j] == entry->id) {
                tb_symbol_prepared_release(capture->associated[j]);
                capture->associated[j] = NULL;
                capture->associated_ids[j] = 0;
            }
        }
        size_t count = capture->current->native_count - n - 1;
        memmove(&capture->current->native[n], &capture->current->native[n + 1],
                count * sizeof(capture->current->native[0]));
        memmove(&capture->native_models[n], &capture->native_models[n + 1],
                count * sizeof(capture->native_models[0]));
        --capture->current->native_count;
    }
    return true;
}


typedef struct {
    TbSetupNative_t        entry;
    TbSymbolPreparedFact_t *fact;
    uint64_t               model;
} NativeAppend_t;


static bool append_native(TbSetupCapture_t *capture, TbSymbolArtifacts_t *artifacts,
                           uint64_t models[TB_SETUP_NATIVE], NativeAppend_t request)
{
    TbSetup_t *candidate = capture->next;
    const char *kind = request.entry.kind == TB_SETUP_NATIVE_WATCH ? "Watch"
        : request.entry.kind == TB_SETUP_NATIVE_MEMORY ? "Memory"
        : request.entry.kind == TB_SETUP_NATIVE_SOURCE ? "Source" : "breakpoint";
    if (candidate->native_count >= TB_SETUP_NATIVE) {
        (void)snprintf(capture->native_error, sizeof(capture->native_error),
                       "Native setup capacity of %u entries exhausted; no save occurred.",
                       (unsigned)TB_SETUP_NATIVE);
        return false;
    }
    if (!request.fact) {
        (void)snprintf(capture->native_error, sizeof(capture->native_error),
                       "Native %s definition %llu has no current metadata; "
                       "review or remove it before saving.",
                       kind, (unsigned long long)request.model);
        return false;
    }

    for (size_t i = 0; i < capture->current->native_count; ++i) {
        const TbSetupNative_t *old = &capture->current->native[i];
        if (request.model && capture->native_models[i] == request.model &&
            old->kind == request.entry.kind && old->pane == request.entry.pane) {
            request.entry.id = old->id;
            break;
        }
    }
    if (!request.entry.id)
        request.entry.id = allocate_id(candidate);
    if (!request.entry.id || !tb_setup_native_selection(artifacts, request.fact, &request.entry)) {
        (void)snprintf(capture->native_error, sizeof(capture->native_error),
                       "Native %s definition %llu lacks complete supported save provenance; "
                       "no save occurred.",
                       kind, (unsigned long long)request.model);
        return false;
    }

    size_t index = candidate->native_count++;
    candidate->native[index] = request.entry;
    models[index] = request.model;
    return true;
}


bool tb_setup_capture_symbols(TbSetupCapture_t *capture, TbSetupNativeCapture_t request)
{
    if (!capture || !capture->current || !capture->next)
        return false;

    capture->native_error[0] = 0;
    uint64_t models[TB_SETUP_NATIVE] = {0};
    *capture->next = *capture->current;
    capture->next->native_count = 0;
    for (size_t i = 0; i < capture->current->native_count; ++i) {
        if (!capture->native_models[i])
            capture->next->native[capture->next->native_count++] = capture->current->native[i];
    }

    bool ok = true;
    size_t count = tb_variables_definitions(request.variables);
    for (size_t i = 0; ok && i < count; ++i) {
        TbWatchDefinition_t definition;
        if (!tb_variables_definition(request.variables, i, &definition))
            return false;
        if (definition.kind != TB_WATCH_NATIVE)
            continue;

        TbSymbolPreparedFact_t *fact = tb_variables_native_definition(request.variables, definition.identity);
        NativeAppend_t item = {
            .entry = {
                .kind   = TB_SETUP_NATIVE_WATCH,
                .format = (unsigned)definition.format
            },
            .fact  = fact,
            .model = definition.identity
        };
        memcpy(item.entry.label, definition.label, sizeof(item.entry.label));
        ok = append_native(capture, request.artifacts, models, item);
        tb_symbol_prepared_release(fact);
    }

    for (int i = 0; ok && i < TB_SETUP_PANES; ++i) {
        const TbSetupPane_t *pane = &capture->current->panes[i];
        if (!pane->used)
            continue;

        TbMemoryDraft_t draft;
        if (tb_memory_draft(request.memory, i, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE) {
            TbSymbolPreparedFact_t *fact = tb_memory_draft_fact(request.memory, i);
            NativeAppend_t item = {
                .entry = {
                    .kind = TB_SETUP_NATIVE_MEMORY,
                    .pane = pane->id
                },
                .fact  = fact,
                .model = pane->id
            };
            if (!draft.text || strlen(draft.text) >= sizeof(item.entry.label))
                ok = false;
            else {
                memcpy(item.entry.label, draft.text, strlen(draft.text) + 1);
                ok = append_native(capture, request.artifacts, models, item);
            }
            tb_symbol_prepared_release(fact);
        }
        TbSymbolPreparedFact_t *fact = NULL;
        char local_path[TB_SETUP_PATH] = {0};
        if (ok && request.source && request.source(request.context, i, &fact, local_path)) {
            NativeAppend_t item = {
                .entry = {
                    .kind  = TB_SETUP_NATIVE_SOURCE,
                    .pane  = pane->id,
                    .label = "Recorded native Source"
                },
                .fact  = fact,
                .model = pane->id
            };
            memcpy(item.entry.local_path, local_path, sizeof(item.entry.local_path));
            ok = append_native(capture, request.artifacts, models, item);
        }
        tb_symbol_prepared_release(fact);
    }

    uint64_t groups[TB_SETUP_BREAKS] = {0};
    uint64_t saved[TB_SETUP_BREAKS] = {0};
    size_t group_count = 0;
    count = tb_break_native_count(request.breakpoints);
    for (size_t i = 0; ok && i < count; ++i) {
        TbNativeBreakView_t view;
        if (!tb_break_native_view(request.breakpoints, i, &view))
            return false;
        if (view.run_to)
            continue;

        size_t group = 0;
        while (group < group_count && groups[group] != view.set)
            ++group;
        bool first = group == group_count;
        if (first && group_count == TB_SETUP_BREAKS)
            return false;

        TbSymbolPreparedFact_t *source = NULL;
        TbSymbolPreparedFact_t *fact = tb_break_native_fact(request.breakpoints, i, &source);
        NativeAppend_t item = {
            .entry = {
                .kind     = TB_SETUP_NATIVE_BREAKPOINT,
                .group    = first ? 1 : saved[group],
                .label    = "Exact native breakpoint",
                .ignore   = view.ignore,
                .hardware = view.hardware
            },
            .fact  = fact,
            .model = view.identity
        };
        ok = append_native(capture, request.artifacts, models, item);
        tb_symbol_prepared_release(fact);
        if (ok && first) {
            size_t last = capture->next->native_count - 1;
            saved[group] = capture->next->native[last].id;
            capture->next->native[last].group = saved[group];
            groups[group_count++] = view.set;
            if (source) {
                NativeAppend_t origin = {
                    .entry = {
                        .kind  = TB_SETUP_NATIVE_SOURCE,
                        .group = saved[group],
                        .label = "Compiled Source breakpoint set"
                    },
                    .fact  = source,
                    .model = view.set
                };
                ok = append_native(capture, request.artifacts, models, origin);
            }
        }
        tb_symbol_prepared_release(source);
    }
    if (!ok || !tb_setup_valid(capture->next)) {
        if (!*capture->native_error)
            (void)snprintf(capture->native_error, sizeof(capture->native_error),
                           "Native setup graph or complete text is unavailable; no save occurred.");
        return false;
    }

    TbSetup_t *previous = capture->current;
    capture->current = capture->next;
    capture->next = previous;
    memcpy(capture->native_models, models, sizeof(models));
    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
        if (capture->associated_ids[i] &&
            native_index(capture->current, capture->associated_ids[i]) == TB_SETUP_NATIVE) {
            tb_symbol_prepared_release(capture->associated[i]);
            capture->associated[i] = NULL;
            capture->associated_ids[i] = 0;
        }
    }
    capture->native_omissions = 0;
    capture->memory_omissions = 0;
    capture->breakpoint_omissions = 0;
    return true;
}


bool tb_setup_capture_native_adopt(TbSetupCapture_t *capture, TbSetupNativeAdoption_t request)
{
    size_t index = capture ? native_index(capture->current, request.saved) : TB_SETUP_NATIVE;
    if (index == TB_SETUP_NATIVE || !request.model)
        return false;
    capture->native_models[index] = request.model;
    return true;
}


void tb_setup_capture_native_clear(TbSetupCapture_t *capture)
{
    if (!capture)
        return;
    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
        tb_symbol_prepared_release(capture->associated[i]);
        capture->associated[i] = NULL;
        capture->associated_ids[i] = 0;
    }
}


bool tb_setup_capture_native_applied(const TbSetupCapture_t *capture, uint64_t identity)
{
    size_t index = capture ? native_index(capture->current, identity) : TB_SETUP_NATIVE;
    return index != TB_SETUP_NATIVE && capture->native_models[index] != 0;
}


bool tb_setup_capture_native_ready(const TbSetupCapture_t *capture, uint64_t identity,
    TbSymbolArtifacts_t *artifacts)
{
    size_t index = capture ? native_index(capture->current, identity) : TB_SETUP_NATIVE;
    if (index == TB_SETUP_NATIVE)
        return false;
    const TbSetupNative_t *selected = &capture->current->native[index];
    for (size_t i = 0; i < capture->current->native_count; ++i) {
        const TbSetupNative_t *entry = &capture->current->native[i];
        if (entry->id != identity && (!selected->group || entry->group != selected->group))
            continue;
        TbSymbolPreparedFact_t *fact = tb_setup_capture_native_fact(capture, entry->id);
        bool valid = fact && tb_setup_native_matches(entry, artifacts, fact) &&
            (!tb_setup_capture_native_applied(capture, entry->id) ||
             (!entry->group && entry->kind == TB_SETUP_NATIVE_SOURCE));
        tb_symbol_prepared_release(fact);
        if (!valid)
            return false;
    }
    return true;
}


bool tb_setup_capture_native_match_set(TbSetupCapture_t *capture, const TbSetupNative_t *reviewed,
    TbSymbolArtifacts_t *artifacts, TbBreakpoints_t *breakpoints)
{
    size_t selected = capture && reviewed ? native_index(capture->current, reviewed->id) : TB_SETUP_NATIVE;
    if (selected == TB_SETUP_NATIVE || !reviewed->group ||
        !tb_setup_native_equal(&capture->current->native[selected], reviewed))
        return false;

    const TbSetupNative_t *origin = NULL;
    size_t   members = 0;
    uint64_t line    = 0;
    for (size_t i = 0; i < capture->current->native_count; ++i) {
        const TbSetupNative_t *entry = &capture->current->native[i];
        if (entry->group != reviewed->group)
            continue;
        if (tb_setup_capture_native_applied(capture, entry->id))
            return false;
        if (entry->kind == TB_SETUP_NATIVE_SOURCE) {
            if (origin)
                return false;
            origin = entry;
        } else if (entry->kind == TB_SETUP_NATIVE_BREAKPOINT) {
            if (!entry->location.line || (line && line != entry->location.line))
                return false;
            line = entry->location.line;
            ++members;
        } else
            return false;
    }
    if (!origin || !members || members > TB_BREAK_ROWS)
        return false;

    TbSymbolPreparedFact_t *source = tb_setup_capture_native_fact(capture, origin->id);
    TbNativeSourceFacts_t compiled;
    bool valid = source && tb_setup_native_matches(origin, artifacts, source) &&
        tb_break_native_source_facts(breakpoints, (TbNativeSourceRequest_t) {
            .source = source,
            .line   = line
        }, &compiled) && compiled.line == line && compiled.count == members;
    tb_symbol_prepared_release(source);
    if (!valid)
        return false;

    size_t   slots[TB_BREAK_ROWS]   = {0};
    uint64_t ids[TB_BREAK_ROWS]     = {0};
    bool     used[TB_SETUP_NATIVE] = {0};
    size_t   retained              = 0;
    for (size_t n = 0; valid && n < compiled.count; ++n) {
        const TbSetupNative_t *matched = NULL;
        for (size_t i = 0; i < capture->current->native_count; ++i) {
            const TbSetupNative_t *entry = &capture->current->native[i];
            if (entry->group == reviewed->group && entry->kind == TB_SETUP_NATIVE_BREAKPOINT &&
                tb_setup_native_matches(entry, artifacts, compiled.facts[n])) {
                if (matched || used[i]) {
                    valid = false;
                    break;
                }
                matched = entry;
                slots[n] = i;
            }
        }
        if (!valid || !matched) {
            valid = false;
            break;
        }
        used[slots[n]] = true;
        ids[n] = matched->id;
        size_t slot = TB_SETUP_NATIVE;
        for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
            if (capture->associated_ids[i] == matched->id) {
                slot = i;
                break;
            }
        }
        if (slot == TB_SETUP_NATIVE) {
            for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
                bool reserved = false;
                for (size_t j = 0; j < n; ++j)
                    reserved = reserved || slots[j] == i;
                if (!capture->associated_ids[i] && !reserved) {
                    slot = i;
                    break;
                }
            }
        }
        slots[n] = slot;
        valid = slot != TB_SETUP_NATIVE && tb_symbol_prepared_retain(compiled.facts[n]);
        if (valid)
            ++retained;
    }
    if (!valid) {
        for (size_t i = 0; i < retained; ++i)
            tb_symbol_prepared_release(compiled.facts[i]);
        return false;
    }

    for (size_t i = 0; i < compiled.count; ++i) {
        tb_symbol_prepared_release(capture->associated[slots[i]]);
        capture->associated[slots[i]] = compiled.facts[i];
        capture->associated_ids[slots[i]] = ids[i];
    }
    return true;
}


bool tb_setup_capture_native_install(TbSetupCapture_t *capture, const TbSetupNative_t *reviewed,
    TbSymbolArtifacts_t *artifacts, TbBreakpoints_t *breakpoints)
{
    size_t selected = capture && reviewed ? native_index(capture->current, reviewed->id) : TB_SETUP_NATIVE;
    if (selected == TB_SETUP_NATIVE || !reviewed->group || !tb_break_native_supported(breakpoints) ||
        !tb_setup_capture_native_ready(capture, reviewed->id, artifacts))
        return false;

    bool valid = tb_setup_native_equal(&capture->current->native[selected], reviewed);
    if (!valid)
        return false;

    TbSymbolPreparedFact_t *facts[TB_SETUP_BREAKS] = {0};
    TbSymbolPreparedFact_t *source = NULL;
    uint64_t ids[TB_SETUP_BREAKS] = {0};
    unsigned ignores[TB_SETUP_BREAKS] = {0};
    uint64_t source_id = 0;
    size_t count = 0;
    bool hardware        = false;
    bool source_required = false;
    for (size_t i = 0; valid && i < capture->current->native_count; ++i) {
        const TbSetupNative_t *entry = &capture->current->native[i];
        if (entry->group != reviewed->group)
            continue;
        TbSymbolPreparedFact_t *fact = tb_setup_capture_native_fact(capture, entry->id);
        valid = fact && tb_setup_native_matches(entry, artifacts, fact) &&
                !tb_setup_capture_native_applied(capture, entry->id);
        if (entry->kind == TB_SETUP_NATIVE_SOURCE && !source) {
            source = fact;
            source_id = entry->id;
        } else if (entry->kind == TB_SETUP_NATIVE_BREAKPOINT && count < TB_SETUP_BREAKS) {
            valid = valid && (!count || hardware == entry->hardware);
            hardware = entry->hardware;
            source_required = source_required || *entry->location.path;
            ids[count] = entry->id;
            ignores[count] = entry->ignore;
            facts[count++] = fact;
        } else {
            tb_symbol_prepared_release(fact);
            valid = false;
        }
    }

    /* A saved point list is not proof of a complete current compiled Source set. */
    valid = valid && (!source_required || source);
    if (valid && source)
        valid = tb_setup_capture_native_match_set(capture, reviewed, artifacts, breakpoints);

    uint64_t set = 0;
    bool installed = valid && count && tb_break_native_add(breakpoints, (TbNativeBreakRequest_t) {
        .source        = source,
        .facts         = facts,
        .count         = count,
        .ignore_counts = ignores,
        .hardware      = hardware
    }, &set);
    if (installed) {
        size_t member = 0;
        for (size_t i = 0; i < tb_break_native_count(breakpoints); ++i) {
            TbNativeBreakView_t view;
            if (tb_break_native_view(breakpoints, i, &view) && view.set == set && member < count)
                (void)tb_setup_capture_native_adopt(capture, (TbSetupNativeAdoption_t) {
                    .saved = ids[member++],
                    .model = view.identity
                });
        }
        if (source_id)
            (void)tb_setup_capture_native_adopt(capture, (TbSetupNativeAdoption_t) {
                .saved = source_id,
                .model = set
            });
    }
    for (size_t i = 0; i < count; ++i)
        tb_symbol_prepared_release(facts[i]);
    tb_symbol_prepared_release(source);
    return installed;
}


const char *tb_setup_capture_native_error(const TbSetupCapture_t *capture)
{
    return capture && *capture->native_error ? capture->native_error
        : "Complete native setup capture is unavailable; no save occurred.";
}
