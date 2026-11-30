#include "symbol/window.h"
#include "symbol/protocol.h"

#include <stdlib.h>
#include <string.h>

enum {
    WINDOW_VERSION       = 2,
    WINDOW_AVAILABLE     = 1,
    WINDOW_TRUNCATED     = 2,
    WINDOW_MAX_PAYLOAD   = TB_SYMBOL_WINDOW_HEADER_BYTES + TB_SYMBOL_WINDOW_SUMMARY_BYTES +
        TB_SYMBOL_WINDOW_ROWS * (TB_SYMBOL_WINDOW_ROW_BYTES +
                                TB_SYMBOL_INDEX_FIELDS * TB_SYMBOL_WINDOW_SUMMARY_BYTES)
};

typedef enum {
    WINDOW_PLAN,
    WINDOW_READ_HEADER,
    WINDOW_ALLOCATE,
    WINDOW_COPY_HEADER,
    WINDOW_ROWS
} WindowPhase_e;

struct tb_symbol_window {
    TbSymbolBudget_t          *account;
    const TbSymbolSearch_t    *search;
    const unsigned char       *input;
    unsigned char             *payload;
    TbSymbolMatchText_t        origin_path;
    TbSymbolWindowView_t       view;
    size_t                     offsets[TB_SYMBOL_WINDOW_ROWS];
    size_t                     bytes;
    size_t                     allocation;
    size_t                     offset;
    size_t                     row;
    size_t                     source_begin;
    size_t                     checked;
    size_t                     count;
    uint64_t                   progress;
    WindowPhase_e              phase;
    TbSymbolOutcome_e          outcome;
};

_Static_assert(sizeof(size_t) <= sizeof(uint64_t), "Window lengths require at most 64-bit size_t");
_Static_assert((unsigned)WINDOW_MAX_PAYLOAD <= (unsigned)TB_SYMBOL_WINDOW_BYTES, "Window wire ceiling");
_Static_assert(sizeof(TbSymbolWindow_t) + WINDOW_MAX_PAYLOAD <= TB_SYMBOL_WINDOW_BYTES,
               "Window ownership ceiling, including construction bookkeeping");

static const unsigned char magic[] = {'T', 'B', 'S', 'W'};

static size_t summary_bytes(uint64_t bytes)
{
    return bytes < TB_SYMBOL_WINDOW_SUMMARY_BYTES ? (size_t)bytes : TB_SYMBOL_WINDOW_SUMMARY_BYTES;
}


static unsigned text_flags(bool available, uint64_t bytes)
{
    return available ? (unsigned)WINDOW_AVAILABLE |
        (bytes > TB_SYMBOL_WINDOW_SUMMARY_BYTES ? (unsigned)WINDOW_TRUNCATED : 0U) : 0U;
}


static bool canonical(uint64_t total, uint64_t begin, uint64_t end)
{
    if (!total)
        return !begin && !end;
    if (begin >= total || begin % TB_SYMBOL_WINDOW_ROWS)
        return false;

    uint64_t remaining = total - begin;

    return end == begin + (remaining < TB_SYMBOL_WINDOW_ROWS ? remaining : TB_SYMBOL_WINDOW_ROWS);
}


static bool valid_scope(const TbSymbolWindowCursor_t *cursor)
{
    return cursor->query.request && cursor->query.consumer && cursor->query.revision &&
           cursor->query.generation && cursor->capture.context && cursor->capture.revision &&
           cursor->capture.content && cursor->capture.content_revision && cursor->capture.slot &&
           (cursor->origin == TB_SYMBOL_COMPANION_ORIGIN_PRIMARY ||
            cursor->origin == TB_SYMBOL_COMPANION_ORIGIN_COMPANION);
}


static TbSymbolWindow_t *create(TbSymbolBudget_t *account)
{
    if (!account || !tb_symbol_budget_reserve(account, sizeof(TbSymbolWindow_t)))
        return NULL;

    TbSymbolWindow_t *window = calloc(1, sizeof(*window));
    if (!window) {
        (void)tb_symbol_budget_release(account, sizeof(TbSymbolWindow_t));
        return NULL;
    }

    window->account = account;

    return window;
}


TbSymbolWindow_t *tb_symbol_window_build(const TbSymbolSearch_t *search, TbSymbolWorkIdentity_t query,
    uint64_t begin, TbSymbolBudget_t *account)
{
    TbSymbolWindowCursor_t cursor = {
        .query = query,
        .begin = begin
    };
    TbSymbolMatchText_t origin_path;
    if (!tb_symbol_search_scope(search, &cursor.capture, &cursor.origin, &origin_path) ||
        !valid_scope(&cursor)) {
        return NULL;
    }

    cursor.total = tb_symbol_search_count(search);
    if (begin > cursor.total)
        return NULL;
    uint64_t remaining = cursor.total - begin;
    cursor.end = begin + (remaining < TB_SYMBOL_WINDOW_ROWS ? remaining : TB_SYMBOL_WINDOW_ROWS);
    if (!canonical(cursor.total, begin, cursor.end))
        return NULL;

    TbSymbolWindow_t *window = create(account);
    if (!window)
        return NULL;

    window->source_begin = (size_t)begin;
    window->search      = search;
    window->origin_path = origin_path;
    window->view.cursor = cursor;
    window->count       = (size_t)(cursor.end - cursor.begin);
    window->bytes       = TB_SYMBOL_WINDOW_HEADER_BYTES + summary_bytes(origin_path.bytes);

    return window;
}


TbSymbolWindow_t *tb_symbol_window_build_singleton(const TbSymbolSearch_t *search,
    TbSymbolWorkIdentity_t query, size_t ordinal, TbSymbolBudget_t *account)
{
    if (!tb_symbol_search_ready(search) || ordinal >= tb_symbol_search_count(search))
        return NULL;

    TbSymbolWindow_t *window = tb_symbol_window_build(search, query, 0, account);
    if (!window)
        return NULL;

    window->source_begin = ordinal;
    window->view.cursor.total = 1;
    window->view.cursor.end = 1;
    window->count = 1;

    return window;
}


TbSymbolWindow_t *tb_symbol_window_decode(const void *payload, size_t bytes, TbSymbolBudget_t *account)
{
    if (!payload || bytes < TB_SYMBOL_WINDOW_HEADER_BYTES || bytes > WINDOW_MAX_PAYLOAD)
        return NULL;

    TbSymbolWindow_t *window = create(account);
    if (!window)
        return NULL;

    window->input = payload;
    window->bytes = bytes;
    window->phase = WINDOW_READ_HEADER;

    return window;
}


static void plan_row(TbSymbolWindow_t *window)
{
    if (window->row == window->count) {
        window->row   = 0;
        window->phase = WINDOW_ALLOCATE;
        return;
    }

    TbSymbolIndexRecord_t record;
    unsigned             matched;
    if (!tb_symbol_search_record(window->search, window->source_begin + window->row,
                                 &record, &matched)) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    window->offsets[window->row++] = window->bytes;
    window->bytes += TB_SYMBOL_WINDOW_ROW_BYTES;
    for (unsigned i = 0; i < TB_SYMBOL_INDEX_FIELDS; ++i)
        window->bytes += summary_bytes(record.fields[i].text.bytes);
}


// NOLINTNEXTLINE(bugprone-easily-swappable-parameters) -- Wire descriptor precedes its separate text span.
static bool read_text(const unsigned char *descriptor, const unsigned char *text, size_t available,
    TbSymbolWindowText_t *field)
{
    uint64_t original = tb_symbol_protocol_get(descriptor, 8);
    uint64_t bytes    = tb_symbol_protocol_get(descriptor + 8, 4);
    unsigned flags    = (unsigned)tb_symbol_protocol_get(descriptor + 12, 4);
    bool     present  = (flags & (unsigned)WINDOW_AVAILABLE) != 0;
    if (bytes > available || bytes != summary_bytes(original) || (!present && original) ||
        flags != text_flags(present, original)) {
        return false;
    }

    *field = (TbSymbolWindowText_t) {
        .text = {
            .data  = bytes ? text : NULL,
            .bytes = (size_t)bytes
        },
        .original_bytes = original,
        .available      = present,
        .truncated      = (flags & (unsigned)WINDOW_TRUNCATED) != 0
    };

    return true;
}


static void read_header(TbSymbolWindow_t *window)
{
    const unsigned char *input = window->input;
    if (memcmp(input, magic, sizeof(magic)) != 0 || tb_symbol_protocol_get(input + 8, 8) != window->bytes) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (tb_symbol_protocol_get(input + 4, 4) != WINDOW_VERSION) {
        window->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }

    TbSymbolWindowCursor_t *cursor = &window->view.cursor;
    cursor->query = (TbSymbolWorkIdentity_t) {
        .request    = tb_symbol_protocol_get(input + 16, 8),
        .consumer   = tb_symbol_protocol_get(input + 24, 8),
        .revision   = tb_symbol_protocol_get(input + 32, 8),
        .generation = tb_symbol_protocol_get(input + 40, 8)
    };
    cursor->capture = (TbSymbolArtifactCapture_t) {
        .context          = tb_symbol_protocol_get(input + 48, 8),
        .revision         = tb_symbol_protocol_get(input + 56, 8),
        .content          = tb_symbol_protocol_get(input + 64, 8),
        .content_revision = tb_symbol_protocol_get(input + 72, 8),
        .slot             = tb_symbol_protocol_get(input + 80, 8),
        .backing = {
            .key = {
                .device = tb_symbol_protocol_get(input + 88, 8),
                .inode  = tb_symbol_protocol_get(input + 96, 8)
            },
            .bytes = tb_symbol_protocol_get(input + 104, 8)
        }
    };
    uint64_t origin = tb_symbol_protocol_get(input + 112, 4);
    if (origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY && origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    cursor->origin = (TbSymbolCompanionOrigin_e)origin;
    cursor->total  = tb_symbol_protocol_get(input + 120, 8);
    cursor->begin  = tb_symbol_protocol_get(input + 128, 8);
    cursor->end    = tb_symbol_protocol_get(input + 136, 8);
    window->count  = (size_t)tb_symbol_protocol_get(input + 116, 4);
    if (!valid_scope(cursor) || !canonical(cursor->total, cursor->begin, cursor->end) ||
        cursor->end - cursor->begin != window->count || window->count > TB_SYMBOL_WINDOW_ROWS ||
        !read_text(input + 144, input + TB_SYMBOL_WINDOW_HEADER_BYTES,
                   window->bytes - TB_SYMBOL_WINDOW_HEADER_BYTES, &window->view.origin_path) ||
        !window->view.origin_path.available) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    window->offset = TB_SYMBOL_WINDOW_HEADER_BYTES + window->view.origin_path.text.bytes;
    if (window->count > (window->bytes - window->offset) / TB_SYMBOL_WINDOW_ROW_BYTES) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    window->phase = WINDOW_ALLOCATE;
}


static void allocate_payload(TbSymbolWindow_t *window)
{
    if (window->bytes > WINDOW_MAX_PAYLOAD ||
        !tb_symbol_budget_reserve(window->account, window->bytes)) {
        window->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    window->allocation = window->bytes;
    window->payload    = malloc(window->bytes);
    if (!window->payload) {
        window->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }

    window->phase = WINDOW_COPY_HEADER;
}


static void put_text(unsigned char *descriptor, TbSymbolIndexText_t field)
{
    tb_symbol_protocol_put(descriptor, field.text.bytes, 8);
    tb_symbol_protocol_put(descriptor + 8, summary_bytes(field.text.bytes), 4);
    tb_symbol_protocol_put(descriptor + 12, text_flags(field.available, field.text.bytes), 4);
}


static void copy_header(TbSymbolWindow_t *window)
{
    unsigned char *output = window->payload;
    if (window->input) {
        memcpy(output, window->input, window->offset);
    } else {
        const TbSymbolWindowCursor_t *cursor = &window->view.cursor;
        uint64_t fields[] = {
            window->bytes, cursor->query.request, cursor->query.consumer,
            cursor->query.revision, cursor->query.generation, cursor->capture.context,
            cursor->capture.revision, cursor->capture.content, cursor->capture.content_revision,
            cursor->capture.slot, cursor->capture.backing.key.device,
            cursor->capture.backing.key.inode, cursor->capture.backing.bytes
        };
        memcpy(output, magic, sizeof(magic));
        tb_symbol_protocol_put(output + 4, WINDOW_VERSION, 4);
        for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
            tb_symbol_protocol_put(output + 8 + i * 8, fields[i], 8);
        tb_symbol_protocol_put(output + 112, cursor->origin, 4);
        tb_symbol_protocol_put(output + 116, window->count, 4);
        tb_symbol_protocol_put(output + 120, cursor->total, 8);
        tb_symbol_protocol_put(output + 128, cursor->begin, 8);
        tb_symbol_protocol_put(output + 136, cursor->end, 8);
        put_text(output + 144, (TbSymbolIndexText_t) {
            .text      = window->origin_path,
            .available = true
        });
        window->offset = TB_SYMBOL_WINDOW_HEADER_BYTES + summary_bytes(window->origin_path.bytes);
        if (window->offset > TB_SYMBOL_WINDOW_HEADER_BYTES) {
            memcpy(output + TB_SYMBOL_WINDOW_HEADER_BYTES, window->origin_path.data,
                   window->offset - TB_SYMBOL_WINDOW_HEADER_BYTES);
        }
    }

    (void)read_text(output + 144, output + TB_SYMBOL_WINDOW_HEADER_BYTES,
                    window->offset - TB_SYMBOL_WINDOW_HEADER_BYTES, &window->view.origin_path);
    window->phase = WINDOW_ROWS;
}


static TbSymbolRecordId_t read_identity(const unsigned char *input, uint64_t content)
{
    return (TbSymbolRecordId_t) {
        .content_id    = content,
        .kind          = (TbSymbolRecordKind_e)tb_symbol_protocol_get(input, 4),
        .section_index = tb_symbol_protocol_get(input + 16, 8),
        .unit_offset   = tb_symbol_protocol_get(input + 24, 8),
        .record_offset = tb_symbol_protocol_get(input + 32, 8)
    };
}


static bool read_row(const TbSymbolWindow_t *window, const unsigned char *input, size_t bytes,
    TbSymbolWindowRow_t *row, size_t *consumed)
{
    if (bytes < TB_SYMBOL_WINDOW_ROW_BYTES ||
        tb_symbol_protocol_get(input, 4) > TB_SYMBOL_RECORD_DYNSYM) {
        return false;
    }

    uint64_t kind  = tb_symbol_protocol_get(input + 4, 4);
    uint64_t role  = tb_symbol_protocol_get(input + 8, 4);
    unsigned flags = (unsigned)tb_symbol_protocol_get(input + 56, 4);
    if ((kind != TB_SYMBOL_ENTITY_FUNCTION && kind != TB_SYMBOL_ENTITY_DATA) ||
        (role != TB_SYMBOL_ROLE_DEFINITION && role != TB_SYMBOL_ROLE_DECLARATION) ||
        (flags & ~15U)) {
        return false;
    }

    TbSymbolWindowRow_t candidate = {
        .identity          = read_identity(input, window->view.cursor.capture.content),
        .kind              = (TbSymbolEntityKind_e)kind,
        .role              = (TbSymbolEntityRole_e)role,
        .line              = tb_symbol_protocol_get(input + 40, 8),
        .column            = tb_symbol_protocol_get(input + 48, 8),
        .matched_fields    = (unsigned)tb_symbol_protocol_get(input + 12, 4),
        .has_line          = (flags & 1U) != 0,
        .has_column        = (flags & 2U) != 0,
        .source_incomplete = (flags & 4U) != 0,
        .source_ambiguous  = (flags & 8U) != 0,
        .source_count      = (uint32_t)tb_symbol_protocol_get(input + 60, 4)
    };
    if (!tb_symbol_record_valid(&candidate.identity) || (candidate.matched_fields & ~7U) ||
        (!candidate.has_line && candidate.line) || (!candidate.has_column && candidate.column)) {
        return false;
    }

    size_t offset = TB_SYMBOL_WINDOW_ROW_BYTES;
    for (unsigned i = 0; i < TB_SYMBOL_INDEX_FIELDS; ++i) {
        if (!read_text(input + 64 + (size_t)i * 16, input + offset, bytes - offset, &candidate.fields[i]))
            return false;
        if (i < TB_SYMBOL_INDEX_SOURCE_PATH && (candidate.matched_fields & (1U << i)) &&
            !candidate.fields[i].available) {
            return false;
        }
        offset += candidate.fields[i].text.bytes;
    }

    if ((candidate.source_count != 0) != candidate.fields[TB_SYMBOL_INDEX_SOURCE_PATH].available)
        return false;

    *row      = candidate;
    *consumed = offset;

    return true;
}


bool tb_symbol_window_singleton(const void *payload, size_t bytes, TbSymbolWindowView_t *view,
    TbSymbolWindowRow_t *row)
{
    if (!payload || !view || !row || bytes < TB_SYMBOL_WINDOW_HEADER_BYTES ||
        bytes > TB_SYMBOL_WINDOW_HEADER_BYTES + TB_SYMBOL_WINDOW_ROW_BYTES +
            (TB_SYMBOL_INDEX_FIELDS + 1) * TB_SYMBOL_WINDOW_SUMMARY_BYTES) {
        return false;
    }

    TbSymbolWindow_t window = {
        .input = payload,
        .bytes = bytes
    };
    read_header(&window);
    size_t consumed;
    TbSymbolWindowRow_t candidate;
    if (window.outcome != TB_SYMBOL_PENDING || window.view.cursor.total != 1 || window.count != 1 ||
        !read_row(&window, window.input + window.offset, bytes - window.offset, &candidate, &consumed) ||
        consumed != bytes - window.offset) {
        return false;
    }

    *view = window.view;
    *row = candidate;

    return true;
}


static void write_row(TbSymbolWindow_t *window)
{
    TbSymbolIndexRecord_t record;
    unsigned             matched;
    if (!tb_symbol_search_record(window->search, window->source_begin + window->row,
                                 &record, &matched)) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    unsigned char *output = window->payload + window->offsets[window->row];
    tb_symbol_protocol_put(output, record.identity.kind, 4);
    tb_symbol_protocol_put(output + 4, record.kind, 4);
    tb_symbol_protocol_put(output + 8, record.role, 4);
    tb_symbol_protocol_put(output + 12, matched, 4);
    tb_symbol_protocol_put(output + 16, record.identity.section_index, 8);
    tb_symbol_protocol_put(output + 24, record.identity.unit_offset, 8);
    tb_symbol_protocol_put(output + 32, record.identity.record_offset, 8);
    tb_symbol_protocol_put(output + 40, record.line, 8);
    tb_symbol_protocol_put(output + 48, record.column, 8);
    tb_symbol_protocol_put(output + 56, (record.has_line ? 1U : 0U) | (record.has_column ? 2U : 0U) |
        (record.source_incomplete ? 4U : 0U) | (record.source_ambiguous ? 8U : 0U), 4);
    uint64_t sources = record.source_count ? record.source_count :
        record.fields[TB_SYMBOL_INDEX_SOURCE_PATH].available ? 1 : 0;
    tb_symbol_protocol_put(output + 60, sources, 4);

    size_t offset = TB_SYMBOL_WINDOW_ROW_BYTES;
    for (unsigned i = 0; i < TB_SYMBOL_INDEX_FIELDS; ++i) {
        put_text(output + 64 + (size_t)i * 16, record.fields[i]);
        size_t bytes = summary_bytes(record.fields[i].text.bytes);
        if (bytes)
            memcpy(output + offset, record.fields[i].text.data, bytes);
        offset += bytes;
    }
    ++window->row;
}


static void decode_row(TbSymbolWindow_t *window)
{
    TbSymbolWindowRow_t row;
    size_t             consumed;
    if (!read_row(window, window->input + window->offset, window->bytes - window->offset,
                  &row, &consumed)) {
        window->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    size_t end = window->row - window->checked < 128 ? window->row : window->checked + 128;
    for (size_t i = window->checked; i < end; ++i) {
        TbSymbolRecordId_t previous = read_identity(window->payload + window->offsets[i],
                                                   window->view.cursor.capture.content);
        if (tb_symbol_record_equal(&previous, &row.identity)) {
            window->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
    }
    window->checked = end;
    if (window->checked < window->row)
        return;

    window->offsets[window->row++] = window->offset;
    memcpy(window->payload + window->offset, window->input + window->offset, consumed);
    window->offset += consumed;
    window->checked = 0;
}


TbSymbolOutcome_e tb_symbol_window_step(TbSymbolWindow_t *window)
{
    if (!window)
        return TB_SYMBOL_MALFORMED;
    if (window->outcome != TB_SYMBOL_PENDING)
        return window->outcome;

    switch (window->phase) {
        case WINDOW_PLAN:        plan_row(window); break;
        case WINDOW_READ_HEADER: read_header(window); break;
        case WINDOW_ALLOCATE:    allocate_payload(window); break;
        case WINDOW_COPY_HEADER: copy_header(window); break;
        case WINDOW_ROWS:
            if (window->row == window->count) {
                if (window->input && window->offset != window->bytes) {
                    window->outcome = TB_SYMBOL_MALFORMED;
                } else {
                    window->outcome     = TB_SYMBOL_SUCCESS;
                    window->search      = NULL;
                    window->input       = NULL;
                    window->origin_path = (TbSymbolMatchText_t) {0};
                }
            } else if (window->input) {
                decode_row(window);
            } else {
                write_row(window);
            }
            break;
    }
    ++window->progress;

    return window->outcome;
}


bool tb_symbol_window_ready(const TbSymbolWindow_t *window)
{
    return window && window->outcome == TB_SYMBOL_SUCCESS;
}


bool tb_symbol_window_view(const TbSymbolWindow_t *window, TbSymbolWindowView_t *view)
{
    if (!tb_symbol_window_ready(window) || !view)
        return false;

    *view = window->view;

    return true;
}


bool tb_symbol_window_row(const TbSymbolWindow_t *window, size_t index, TbSymbolWindowRow_t *row)
{
    if (!tb_symbol_window_ready(window) || !row || index >= window->count)
        return false;

    size_t consumed;
    size_t offset = window->offsets[index];

    return read_row(window, window->payload + offset, window->bytes - offset, row, &consumed);
}


bool tb_symbol_window_payload(const TbSymbolWindow_t *window, TbSymbolMatchText_t *payload)
{
    if (!tb_symbol_window_ready(window) || !payload)
        return false;

    *payload = (TbSymbolMatchText_t) {
        .data  = window->payload,
        .bytes = window->bytes
    };

    return true;
}


bool tb_symbol_window_adjacent(const TbSymbolWindow_t *window, bool next, TbSymbolWindowCursor_t *cursor)
{
    if (!tb_symbol_window_ready(window) || !cursor)
        return false;

    TbSymbolWindowCursor_t candidate = window->view.cursor;
    if (next) {
        if (candidate.end == candidate.total)
            return false;
        candidate.begin = candidate.end;
        uint64_t remaining = candidate.total - candidate.begin;
        candidate.end = candidate.begin +
            (remaining < TB_SYMBOL_WINDOW_ROWS ? remaining : TB_SYMBOL_WINDOW_ROWS);
    } else {
        if (!candidate.begin)
            return false;
        candidate.end = candidate.begin;
        candidate.begin -= TB_SYMBOL_WINDOW_ROWS;
    }
    *cursor = candidate;

    return true;
}


bool tb_symbol_window_cancel(TbSymbolWindow_t *window)
{
    if (!window || window->outcome != TB_SYMBOL_PENDING)
        return false;

    window->outcome = TB_SYMBOL_CANCELLED;

    return true;
}


uint64_t tb_symbol_window_progress(const TbSymbolWindow_t *window)
{
    return window ? window->progress : 0;
}


void tb_symbol_window_destroy(TbSymbolWindow_t *window)
{
    if (!window)
        return;

    TbSymbolBudget_t *account = window->account;
    size_t            bytes = sizeof(*window) + window->allocation;
    free(window->payload);
    free(window);
    (void)tb_symbol_budget_release(account, bytes);
}
