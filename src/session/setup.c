/* Standard POSIX feature selection. */
#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) */
#include "session/setup.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool text_valid(const char *text, size_t size, bool empty)
{
    size_t n = strnlen(text, size);

    if (n == size || (!n && !empty))
        return false;

    for (size_t i = 0; i < n; ++i) {
        unsigned char c = (unsigned char)text[i];

        if (c < 32 || c == 127)
            return false;

        if (c < 128)
            continue;

        unsigned count = c >= 0xc2 && c <= 0xdf   ? 1
                         : c >= 0xe0 && c <= 0xef ? 2
                         : c >= 0xf0 && c <= 0xf4 ? 3
                                                  : 0;

        if (!count || n - i - 1 < count)
            return false;

        unsigned value = c & (0x7fU >> (count + 1));

        for (unsigned j = 0; j < count; ++j) {
            c = (unsigned char)text[++i];
            if ((c & 0xc0U) != 0x80)
                return false;

            value = value * 64 + (c & 0x3fU);
        }
        if (value < (count == 1   ? 0xa0U
                     : count == 2 ? 0x800U
                                  : 0x10000U) ||
            value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
            return false;
        }
    }

    return true;
}


static bool tree(const TbSetup_t *s, int node, bool visited[TB_SETUP_NODES], bool panes[TB_SETUP_PANES])
{
    if (node < 0 || node >= TB_SETUP_NODES || visited[node] || !s->nodes[node].used)
        return false;

    visited[node]          = true;
    const TbSetupNode_t *n = &s->nodes[node];

    if (n->pane >= 0) {
        if (n->pane >= TB_SETUP_PANES || panes[n->pane] || !s->panes[n->pane].used)
            return false;

        panes[n->pane] = true;
        return n->first == -1 && n->second == -1;
    }

    return n->pane == -1 && n->ratio > 0 && n->ratio < 10000 && n->direction >= 0 && n->direction <= 1 &&
           tree(s, n->first, visited, panes) && tree(s, n->second, visited, panes);
}


static bool identity(uint64_t id, uint64_t next, uint64_t ids[], size_t *count)
{
    if (!id || id >= next || id > INT64_MAX)
        return false;

    for (size_t i = 0; i < *count; ++i) {
        if (ids[i] == id)
            return false;
    }
    ids[(*count)++] = id;

    return true;
}


bool tb_setup_valid(const TbSetup_t *s)
{
    if (!s || !s->next_id || s->next_id > INT64_MAX || s->watch_count > TB_SETUP_WATCHES ||
        s->break_count > TB_SETUP_BREAKS || s->native_count > TB_SETUP_NATIVE ||
        s->row_ratio <= 0 || s->row_ratio >= 10000) {
        return false;
    }

    int total = 0;

    for (size_t i = 0; i < 3; ++i) {
        if (s->columns[i] <= 0 || s->columns[i] >= 10000)
            return false;

        total += s->columns[i];
    }

    if (total != 10000)
        return false;

    bool visited[TB_SETUP_NODES] = {0}, panes[TB_SETUP_PANES] = {0};

    for (size_t i = 0; i < 6; ++i) {
        if (!tree(s, s->roots[i], visited, panes))
            return false;
    }

    for (size_t i = 0; i < TB_SETUP_NODES; ++i) {
        if (s->nodes[i].used != visited[i])
            return false;
    }

    uint64_t ids[TB_SETUP_PANES * TB_SETUP_SOURCES + TB_SETUP_WATCHES + TB_SETUP_BREAKS +
                 TB_SETUP_NATIVE];
    size_t   count = 0;

    for (size_t i = 0; i < TB_SETUP_PANES; ++i) {
        const TbSetupPane_t *p = &s->panes[i];

        if (p->used != panes[i])
            return false;

        if (!p->used)
            continue;

        if (!identity(p->id, s->next_id, ids, &count) || p->tab_count < 1 || p->tab_count > TB_SETUP_VIEWS ||
            p->selected < 0 || p->selected >= TB_SETUP_VIEWS || p->source_count >= TB_SETUP_SOURCES ||
            !text_valid(p->memory_expression, sizeof(p->memory_expression), true) || !p->memory_bytes ||
            p->memory_bytes > 1024 ||
            (p->memory_group != 1 && p->memory_group != 2 && p->memory_group != 4 && p->memory_group != 8)) {
            return false;
        }
        bool tabs[TB_SETUP_VIEWS] = {0};

        for (int j = 0; j < p->tab_count; ++j) {
            int tab = p->tabs[j];

            if (tab < 0 || tab >= TB_SETUP_VIEWS || tabs[tab])
                return false;

            tabs[tab] = true;
        }
        if (!tabs[p->selected])
            return false;

        bool selected = !p->source_selected;

        for (size_t j = 0; j < p->source_count; ++j) {
            const TbSetupSource_t *f = &p->sources[j];

            if (!identity(f->id, s->next_id, ids, &count) || !text_valid(f->file, sizeof(f->file), false) ||
                !text_valid(f->full, sizeof(f->full), true)) {
                return false;
            }
            selected = selected || p->source_selected == f->id;
            for (size_t k = 0; k < j; ++k) {
                if (strcmp(f->file, p->sources[k].file) == 0 && strcmp(f->full, p->sources[k].full) == 0)
                    return false;
            }
        }
        if (!selected)
            return false;
    }

    for (size_t i = 0; i < s->watch_count; ++i) {
        const TbSetupWatch_t *w = &s->watches[i];

        if (!identity(w->id, s->next_id, ids, &count) ||
            !text_valid(w->expression, sizeof(w->expression), false) || w->format < 0 || w->format >= 5) {
            return false;
        }
    }

    for (size_t i = 0; i < s->break_count; ++i) {
        const TbSetupBreak_t *b = &s->breaks[i];

        if (!identity(b->id, s->next_id, ids, &count) ||
            !text_valid(b->location, sizeof(b->location), *b->source != 0) ||
            !text_valid(b->source, sizeof(b->source), true) ||
            !text_valid(b->condition, sizeof(b->condition), true) ||
            (*b->mapping.path && (!text_valid(b->mapping.path, sizeof(b->mapping.path), false) ||
                                  !text_valid(b->mapping.identity, sizeof(b->mapping.identity), false) ||
                                  b->mapping.begin >= b->mapping.end)) ||
            ((*b->source != 0) != (b->line != 0)) || (!b->ignore_set && b->ignore)) {
            return false;
        }
    }

    for (size_t i = 0; i < s->native_count; ++i) {
        const TbSetupNative_t *entry = &s->native[i];
        if (!identity(entry->id, s->next_id, ids, &count) || !tb_setup_native_valid(entry))
            return false;

        bool group = !entry->group;
        for (size_t j = 0; j < s->native_count; ++j)
            group = group || (s->native[j].id == entry->group &&
                              s->native[j].kind == TB_SETUP_NATIVE_BREAKPOINT);
        if (!group)
            return false;
    }

    return true;
}


/* The descriptor codec keeps integer bounds and mandatory field checking in one
 * place. Arrays and ownership are handled explicitly below. */
typedef enum {
    NUMBER,
    FLAG,
    STRING,
    HEX
} Kind_e;

typedef struct {
    const char *name;
    size_t      offset;
    size_t      size;
    Kind_e      kind;
    uint64_t    max;
} Field_t;

#define NUM(type, n, m)                                                      \
    {                                                                        \
        #n,                                                                  \
        offsetof(type, n),                                                   \
        sizeof(((type *)0)->n),                                              \
        NUMBER,                                                              \
        m                                                                    \
    }
#define HEXNUM(type, n)                                                      \
    {                                                                        \
        #n,                                                                  \
        offsetof(type, n),                                                   \
        sizeof(((type *)0)->n),                                              \
        HEX,                                                                 \
        UINT64_MAX                                                           \
    }
#define STR(type, n)                                                         \
    {                                                                        \
        #n,                                                                  \
        offsetof(type, n),                                                   \
        sizeof(((type *)0)->n),                                              \
        STRING,                                                              \
        0                                                                    \
    }
#define BOOL(type, n)                                                        \
    {                                                                        \
        #n,                                                                  \
        offsetof(type, n),                                                   \
        sizeof(((type *)0)->n),                                              \
        FLAG,                                                                \
        0                                                                    \
    }

static const Field_t source_fields[] = {
    NUM(TbSetupSource_t, id, INT64_MAX),
    STR(TbSetupSource_t, file),
    STR(TbSetupSource_t, full)
};

static const Field_t watch_fields[] = {
    NUM(TbSetupWatch_t, id, INT64_MAX),
    STR(TbSetupWatch_t, expression),
    NUM(TbSetupWatch_t, format, 4)
};

static const Field_t break_fields[] = {
    NUM(TbSetupBreak_t, id, INT64_MAX),
    STR(TbSetupBreak_t, location),
    STR(TbSetupBreak_t, source),
    STR(TbSetupBreak_t, condition),
    NUM(TbSetupBreak_t, line, UINT_MAX),
    NUM(TbSetupBreak_t, ignore, UINT_MAX),
    BOOL(TbSetupBreak_t, enabled),
    BOOL(TbSetupBreak_t, ignore_set),
    BOOL(TbSetupBreak_t, hardware)
};

static const Field_t mapping_fields[] = {
    STR(TbSetupMapping_t, path),
    STR(TbSetupMapping_t, identity),
    HEXNUM(TbSetupMapping_t, bias),
    HEXNUM(TbSetupMapping_t, begin),
    HEXNUM(TbSetupMapping_t, end)
};

static const Field_t pane_fields[] = {
    NUM(TbSetupPane_t, id, INT64_MAX),
    NUM(TbSetupPane_t, selected, TB_SETUP_VIEWS - 1),
    NUM(TbSetupPane_t, source_selected, INT64_MAX),
    STR(TbSetupPane_t, memory_expression),
    NUM(TbSetupPane_t, memory_bytes, 1024),
    NUM(TbSetupPane_t, memory_group, 8)
};

static const Field_t native_fields[] = {
    NUM(TbSetupNative_t, id, INT64_MAX),
    NUM(TbSetupNative_t, kind, TB_SETUP_NATIVE_BREAKPOINT),
    NUM(TbSetupNative_t, pane, INT64_MAX),
    NUM(TbSetupNative_t, group, INT64_MAX),
    STR(TbSetupNative_t, label),
    NUM(TbSetupNative_t, format, 4),
    NUM(TbSetupNative_t, ignore, UINT_MAX),
    BOOL(TbSetupNative_t, hardware),
    HEXNUM(TbSetupNative_t, artifact_bytes),
    STR(TbSetupNative_t, digest),
    STR(TbSetupNative_t, origin),
    STR(TbSetupNative_t, local_path)
};

static const Field_t native_record_fields[] = {
    HEXNUM(TbSetupNativeRecord_t, kind),
    HEXNUM(TbSetupNativeRecord_t, section),
    HEXNUM(TbSetupNativeRecord_t, unit),
    HEXNUM(TbSetupNativeRecord_t, offset)
};

static const Field_t native_location_fields[] = {
    HEXNUM(TbSetupNativeLocation_t, kind),
    HEXNUM(TbSetupNativeLocation_t, section),
    HEXNUM(TbSetupNativeLocation_t, address),
    HEXNUM(TbSetupNativeLocation_t, bytes),
    HEXNUM(TbSetupNativeLocation_t, line),
    HEXNUM(TbSetupNativeLocation_t, derivation),
    HEXNUM(TbSetupNativeLocation_t, row),
    HEXNUM(TbSetupNativeLocation_t, operation),
    STR(TbSetupNativeLocation_t, path)
};

static bool add(json_object *o, const char *name, json_object *v)
{
    if (!v)
        return false;

    if (json_object_object_add(o, name, v) == 0)
        return true;

    json_object_put(v);

    return false;
}


static bool append(json_object *a, json_object *v)
{
    if (!v)
        return false;

    if (json_object_array_add(a, v) == 0)
        return true;

    json_object_put(v);

    return false;
}


static json_object *encode_fields(const void *data, const Field_t *fields, size_t count)
{
    json_object *o = json_object_new_object();

    if (!o)
        return NULL;

    for (size_t i = 0; i < count; ++i) {
        const Field_t *f = &fields[i];
        const char    *p = (const char *)data + f->offset;
        json_object   *v;

        if (f->kind == STRING) {
            v = json_object_new_string(p);
        } else if (f->kind == HEX) {
            char     hex[17];
            uint64_t n;
            memcpy(&n, p, sizeof(n));
            (void)snprintf(hex, sizeof(hex), "%016llx", (unsigned long long)n);
            v = json_object_new_string(hex);
        } else if (f->kind == FLAG) {
            v = json_object_new_boolean(*(const bool *)p);
        } else {
            uint64_t n = 0;

            if (f->size == sizeof(uint64_t)) {
                memcpy(&n, p, sizeof(n));
            } else {
                unsigned value = 0;
                memcpy(&value, p, f->size);
                n = value;
            }
            v = json_object_new_int64((int64_t)n);
        }
        if (!add(o, f->name, v)) {
            json_object_put(o);
            return NULL;
        }
    }

    return o;
}


static bool decode_fields(json_object *o, void *data, const Field_t *fields, size_t count, size_t extra)
{
    if (!o || !json_object_is_type(o, json_type_object) ||
        json_object_object_length(o) != (int)(count + extra)) {
        return false;
    }

    for (size_t i = 0; i < count; ++i) {
        const Field_t *f = &fields[i];
        char          *p = (char *)data + f->offset;
        json_object   *v = NULL;

        if (!json_object_object_get_ex(o, f->name, &v))
            return false;

        if (f->kind == STRING) {
            if (!json_object_is_type(v, json_type_string))
                return false;

            const char *s = json_object_get_string(v);
            size_t      n = (size_t)json_object_get_string_len(v);

            if (n >= f->size || strlen(s) != n || !text_valid(s, f->size, true))
                return false;

            memcpy(p, s, n + 1);
        } else if (f->kind == HEX) {
            if (!json_object_is_type(v, json_type_string) || json_object_get_string_len(v) != 16)
                return false;

            const char *hex = json_object_get_string(v);
            uint64_t    n   = 0;

            for (size_t j = 0; j < 16; ++j) {
                unsigned char c     = (unsigned char)hex[j];
                unsigned      digit = c >= '0' && c <= '9' ? c - '0' :
                                 c >= 'a' && c <= 'f' ? c - 'a' + 10 : 16;

                if (digit == 16)
                    return false;

                n = n * 16 + digit;
            }
            memcpy(p, &n, sizeof(n));
        } else if (f->kind == FLAG) {
            if (!json_object_is_type(v, json_type_boolean))
                return false;

            *(bool *)p = json_object_get_boolean(v) != 0;
        } else {
            if (!json_object_is_type(v, json_type_int) || json_object_get_int64(v) < 0 ||
                json_object_get_uint64(v) > f->max) {
                return false;
            }

            uint64_t n = json_object_get_uint64(v);

            if (f->size == sizeof(n)) {
                memcpy(p, &n, sizeof(n));
            } else {
                unsigned value = (unsigned)n;
                memcpy(p, &value, f->size);
            }
        }
    }

    return true;
}


static json_object *integers(const int *values, size_t count)
{
    json_object *a = json_object_new_array();

    if (!a)
        return NULL;

    for (size_t i = 0; i < count; ++i) {
        if (!append(a, json_object_new_int(values[i]))) {
            json_object_put(a);
            return NULL;
        }
    }

    return a;
}


static json_object *array(json_object *o, const char *name, size_t maximum)
{
    json_object *a = NULL;

    return json_object_object_get_ex(o, name, &a) && json_object_is_type(a, json_type_array) &&
                   json_object_array_length(a) <= maximum
               ? a
               : NULL;
}


static bool get_integers(json_object *a, int *out, size_t count)
{
    if (!a || json_object_array_length(a) != count)
        return false;

    for (size_t i = 0; i < count; ++i) {
        json_object *v = json_object_array_get_idx(a, i);

        if (!json_object_is_type(v, json_type_int) || json_object_get_int64(v) < -1 ||
            json_object_get_int64(v) > INT_MAX) {
            return false;
        }
        out[i] = json_object_get_int(v);
    }

    return true;
}


#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
bool tb_setup_native_valid(const TbSetupNative_t *entry)
{
    if (!entry || !entry->id || entry->id > INT64_MAX || entry->kind < TB_SETUP_NATIVE_WATCH ||
        entry->kind > TB_SETUP_NATIVE_BREAKPOINT || entry->pane > INT64_MAX ||
        entry->group > INT64_MAX || !entry->artifact_bytes || entry->record.kind < 1 ||
        entry->record.kind > 3 || entry->source.kind > 3 || entry->location.kind > 2 ||
        entry->format > 4 || !text_valid(entry->origin, sizeof(entry->origin), false) ||
        !text_valid(entry->label, sizeof(entry->label), false) ||
        !text_valid(entry->local_path, sizeof(entry->local_path), true) ||
        (entry->kind != TB_SETUP_NATIVE_SOURCE && *entry->local_path) ||
        !text_valid(entry->location.path, sizeof(entry->location.path), true) ||
        strnlen(entry->digest, sizeof(entry->digest)) != 64)
        return false;

    for (size_t i = 0; i < 64; ++i) {
        char c = entry->digest[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    }
    if ((entry->record.kind != 1 && entry->record.unit) ||
        (entry->source.kind != 1 && entry->source.unit) ||
        (!entry->source.kind && (entry->source.section || entry->source.offset)))
        return false;

    if (entry->kind != TB_SETUP_NATIVE_BREAKPOINT && (entry->ignore || entry->hardware))
        return false;
    if (entry->kind != TB_SETUP_NATIVE_WATCH && entry->format)
        return false;
    if (entry->kind == TB_SETUP_NATIVE_SOURCE)
        return ((entry->pane != 0) != (entry->group != 0)) && entry->location.kind == 0 &&
               entry->source.kind == 1 && entry->location.line &&
               *entry->location.path;
    if (entry->kind == TB_SETUP_NATIVE_BREAKPOINT)
        return !entry->pane && entry->group && entry->location.kind == 1;

    return entry->location.kind == 2 && !entry->group &&
           ((entry->kind == TB_SETUP_NATIVE_MEMORY) == (entry->pane != 0));
}


static bool native_record_equal(TbSetupNativeRecord_t left, TbSetupNativeRecord_t right)
{
    return left.kind == right.kind && left.section == right.section &&
           left.unit == right.unit && left.offset == right.offset;
}


bool tb_setup_native_equal(const TbSetupNative_t *left, const TbSetupNative_t *right)
{
    if (!tb_setup_native_valid(left) || !tb_setup_native_valid(right))
        return false;

    const TbSetupNativeLocation_t *a = &left->location;
    const TbSetupNativeLocation_t *b = &right->location;
    return left->id == right->id && left->kind == right->kind && left->pane == right->pane &&
           left->group == right->group && left->format == right->format &&
           left->ignore == right->ignore && left->hardware == right->hardware &&
           left->artifact_bytes == right->artifact_bytes && !strcmp(left->digest, right->digest) &&
           !strcmp(left->origin, right->origin) && !strcmp(left->label, right->label) &&
           !strcmp(left->local_path, right->local_path) &&
           native_record_equal(left->record, right->record) &&
           native_record_equal(left->source, right->source) && a->kind == b->kind &&
           a->section == b->section && a->address == b->address && a->bytes == b->bytes &&
           a->line == b->line && a->derivation == b->derivation && a->row == b->row &&
           a->operation == b->operation && !strcmp(a->path, b->path);
}


json_object *tb_setup_native_encode(const TbSetupNative_t *entry)
{
    if (!tb_setup_native_valid(entry))
        return NULL;

    json_object *object = encode_fields(entry, native_fields, COUNT(native_fields));
    bool ok = object &&
        add(object, "record", encode_fields(&entry->record, native_record_fields,
                                             COUNT(native_record_fields))) &&
        add(object, "source", encode_fields(&entry->source, native_record_fields,
                                             COUNT(native_record_fields))) &&
        add(object, "location", encode_fields(&entry->location, native_location_fields,
                                               COUNT(native_location_fields)));
    if (!ok) {
        json_object_put(object);
        return NULL;
    }
    return object;
}


bool tb_setup_native_decode(json_object *object, TbSetupNative_t *entry)
{
    if (!entry)
        return false;

    TbSetupNative_t candidate = {0};
    json_object *record = NULL;
    json_object *source = NULL;
    json_object *location = NULL;
    if (!decode_fields(object, &candidate, native_fields, COUNT(native_fields), 3) ||
        !json_object_object_get_ex(object, "record", &record) ||
        !json_object_object_get_ex(object, "source", &source) ||
        !json_object_object_get_ex(object, "location", &location) ||
        !decode_fields(record, &candidate.record, native_record_fields, COUNT(native_record_fields), 0) ||
        !decode_fields(source, &candidate.source, native_record_fields, COUNT(native_record_fields), 0) ||
        !decode_fields(location, &candidate.location, native_location_fields,
                        COUNT(native_location_fields), 0) || !tb_setup_native_valid(&candidate))
        return false;

    *entry = candidate;
    return true;
}


json_object *tb_setup_encode(const TbSetup_t *s)
{
    if (!tb_setup_valid(s))
        return NULL;

    json_object *o       = json_object_new_object();
    json_object *nodes   = json_object_new_array();
    json_object *panes   = json_object_new_array();
    json_object *watches = json_object_new_array();
    json_object *breaks  = json_object_new_array();
    bool ok             = o && nodes && panes && watches && breaks;

    for (size_t i = 0; ok && i < TB_SETUP_NODES; ++i) {
        const TbSetupNode_t *n         = &s->nodes[i];
        int                  values[6] = {0};

        if (n->used) {
            values[0] = 1;
            values[1] = n->pane;
            values[2] = n->first;
            values[3] = n->second;
            if (n->pane < 0) {
                values[4] = n->ratio;
                values[5] = n->direction;
            }
        }
        ok = append(nodes, integers(values, COUNT(values)));
    }

    for (size_t i = 0; ok && i < TB_SETUP_PANES; ++i) {
        const TbSetupPane_t *p = &s->panes[i];

        if (!p->used) {
            ok = json_object_array_add(panes, NULL) == 0;
            continue;
        }

        json_object *v       = encode_fields(p, pane_fields, COUNT(pane_fields));
        json_object *sources = json_object_new_array();
        ok = v && sources;
        for (size_t j = 0; ok && j < p->source_count; ++j)
            ok = append(sources, encode_fields(&p->sources[j], source_fields, COUNT(source_fields)));
        if (ok) {
            ok      = add(v, "sources", sources);
            sources = NULL;
        }
        if (ok)
            ok = add(v, "tabs", integers(p->tabs, (size_t)p->tab_count));
        json_object_put(sources);
        if (ok) {
            ok = append(panes, v);
        } else {
            json_object_put(v);
        }
    }

    for (size_t i = 0; ok && i < s->watch_count; ++i)
        ok = append(watches, encode_fields(&s->watches[i], watch_fields, COUNT(watch_fields)));
    for (size_t i = 0; ok && i < s->break_count; ++i) {
        json_object *v = encode_fields(&s->breaks[i], break_fields, COUNT(break_fields));
        ok = v &&
             (!*s->breaks[i].mapping.path ||
              add(v, "mapping", encode_fields(&s->breaks[i].mapping, mapping_fields, COUNT(mapping_fields))));
        if (ok) {
            ok = append(breaks, v);
        } else {
            json_object_put(v);
        }
    }
    ok = ok && add(o, "next_id", json_object_new_int64((int64_t)s->next_id)) &&
         add(o, "row_ratio", json_object_new_int(s->row_ratio)) &&
         add(o, "columns", integers(s->columns, 3)) && add(o, "roots", integers(s->roots, 6));
    if (ok) {
        ok    = add(o, "nodes", nodes);
        nodes = NULL;
    }

    if (ok) {
        ok    = add(o, "panes", panes);
        panes = NULL;
    }

    if (ok) {
        ok      = add(o, "watches", watches);
        watches = NULL;
    }

    if (ok) {
        ok     = add(o, "breaks", breaks);
        breaks = NULL;
    }
    if (ok && s->native_count) {
        json_object *native = json_object_new_object();
        json_object *entries = json_object_new_array();
        ok = native && entries;
        for (size_t i = 0; ok && i < s->native_count; ++i)
            ok = append(entries, tb_setup_native_encode(&s->native[i]));
        if (ok) {
            ok = add(native, "version", json_object_new_int(1));
            if (ok) {
                ok = add(native, "entries", entries);
                entries = NULL;
            }
        }
        json_object_put(entries);
        if (ok)
            ok = add(o, "native", native);
        else
            json_object_put(native);
    }
    json_object_put(nodes);
    json_object_put(panes);
    json_object_put(watches);
    json_object_put(breaks);
    if (!ok) {
        json_object_put(o);
        return NULL;
    }

    return o;
}


TbSetup_t *tb_setup_decode(json_object *o)
{
    static const Field_t fields[] = {
        NUM(TbSetup_t, next_id, INT64_MAX),
        NUM(TbSetup_t, row_ratio, 9999)
    };

    json_object *native = NULL;
    json_object *entries = NULL;
    json_object *version = NULL;
    bool has_native = o && json_object_is_type(o, json_type_object) &&
                      json_object_object_get_ex(o, "native", &native);
    if (has_native && native && json_object_is_type(native, json_type_object))
        entries = array(native, "entries", TB_SETUP_NATIVE);
    if (has_native && (!native || !json_object_is_type(native, json_type_object) ||
        json_object_object_length(native) != 2 ||
        !json_object_object_get_ex(native, "version", &version) ||
        !json_object_is_type(version, json_type_int) || json_object_get_int64(version) != 1 ||
        !entries || !json_object_array_length(entries)))
        return NULL;

    /* Reject shallow malformed records before allocating a full bounded model. */
    if (!o || !json_object_is_type(o, json_type_object) ||
        json_object_object_length(o) != (has_native ? 9 : 8) ||
        !array(o, "columns", 3) || !array(o, "roots", 6) || !array(o, "nodes", TB_SETUP_NODES) ||
        !array(o, "panes", TB_SETUP_PANES) || !array(o, "watches", TB_SETUP_WATCHES) ||
        !array(o, "breaks", TB_SETUP_BREAKS)) {
        return NULL;
    }

    if (json_object_array_length(array(o, "columns", 3)) != 3 ||
        json_object_array_length(array(o, "roots", 6)) != 6 ||
        json_object_array_length(array(o, "nodes", TB_SETUP_NODES)) != TB_SETUP_NODES ||
        json_object_array_length(array(o, "panes", TB_SETUP_PANES)) != TB_SETUP_PANES) {
        return NULL;
    }

    TbSetup_t *s = calloc(1, sizeof(*s));

    if (!s)
        return NULL;

    bool         ok      = decode_fields(o, s, fields, COUNT(fields), has_native ? 7 : 6) &&
                           get_integers(array(o, "columns", 3), s->columns, 3) &&
                           get_integers(array(o, "roots", 6), s->roots, 6);
    json_object *nodes   = ok ? array(o, "nodes", TB_SETUP_NODES) : NULL;
    json_object *panes   = ok ? array(o, "panes", TB_SETUP_PANES) : NULL;
    json_object *watches = ok ? array(o, "watches", TB_SETUP_WATCHES) : NULL;
    json_object *breaks  = ok ? array(o, "breaks", TB_SETUP_BREAKS) : NULL;
    ok = ok && nodes && panes && watches && breaks && json_object_array_length(nodes) == TB_SETUP_NODES &&
         json_object_array_length(panes) == TB_SETUP_PANES;
    for (size_t i = 0; ok && i < TB_SETUP_NODES; ++i) {
        int          v[6];
        json_object *a = json_object_array_get_idx(nodes, i);
        ok = a && json_object_is_type(a, json_type_array) && get_integers(a, v, 6) && v[0] >= 0 && v[0] <= 1;
        if (ok) {
            s->nodes[i] = (TbSetupNode_t) {
                v[0] != 0,
                v[1],
                v[2],
                v[3],
                v[4],
                v[5]
            };
        }
    }

    for (size_t i = 0; ok && i < TB_SETUP_PANES; ++i) {
        TbSetupPane_t *p = &s->panes[i];
        json_object   *v = json_object_array_get_idx(panes, i);

        if (!v)
            continue;

        p->used = true;
        ok      = decode_fields(v, p, pane_fields, COUNT(pane_fields), 2);
        json_object *sources = ok ? array(v, "sources", TB_SETUP_SOURCES - 1) : NULL;
        json_object *tabs    = ok ? array(v, "tabs", TB_SETUP_VIEWS) : NULL;
        ok = ok && sources && tabs;
        if (!ok)
            break;

        p->source_count = json_object_array_length(sources);
        p->tab_count    = (int)json_object_array_length(tabs);
        ok              = get_integers(tabs, p->tabs, (size_t)p->tab_count);
        for (size_t j = 0; ok && j < p->source_count; ++j) {
            ok = decode_fields(json_object_array_get_idx(sources, j), &p->sources[j], source_fields,
                               COUNT(source_fields), 0);
        }
    }

    if (ok) {
        s->watch_count = json_object_array_length(watches);
        s->break_count = json_object_array_length(breaks);
        for (size_t i = 0; ok && i < s->watch_count; ++i) {
            ok = decode_fields(json_object_array_get_idx(watches, i), &s->watches[i], watch_fields,
                               COUNT(watch_fields), 0);
        }
        for (size_t i = 0; ok && i < s->break_count; ++i) {
            json_object *v       = json_object_array_get_idx(breaks, i);
            json_object *mapping = NULL;
            bool         present = v && json_object_object_get_ex(v, "mapping", &mapping);
            ok = decode_fields(v, &s->breaks[i], break_fields, COUNT(break_fields), present ? 1 : 0) &&
                 (!present ||
                  (decode_fields(mapping, &s->breaks[i].mapping, mapping_fields, COUNT(mapping_fields), 0) &&
                   *s->breaks[i].mapping.path));
        }
    }

    if (ok && has_native) {
        s->native_count = json_object_array_length(entries);
        for (size_t i = 0; ok && i < s->native_count; ++i)
            ok = tb_setup_native_decode(json_object_array_get_idx(entries, i), &s->native[i]);
    }

    if (!ok || !tb_setup_valid(s)) {
        free(s);
        return NULL;
    }

    return s;
}


bool tb_setup_equal(const TbSetup_t *left, const TbSetup_t *right)
{
    json_object *a = tb_setup_encode(left);
    json_object *b = tb_setup_encode(right);
    /* Allocator progress alone is not a changed workspace definition. */
    if (a)
        json_object_object_del(a, "next_id");
    if (b)
        json_object_object_del(b, "next_id");
    bool equal = a && b && json_object_equal(a, b);
    json_object_put(a);
    json_object_put(b);

    return equal;
}
