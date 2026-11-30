#include "symbol/merged.h"
#include "symbol/order.h"
#include "symbol/protocol.h"

#include <stdlib.h>
#include <string.h>

static const unsigned char merged_magic[] = {0x54, 0x42, 0x4d, 0x57};

enum {
    MERGED_HEADER  = 104,
    MERGED_ROW_MAX = 16 + TB_SYMBOL_WINDOW_HEADER_BYTES + TB_SYMBOL_WINDOW_ROW_BYTES +
        (TB_SYMBOL_INDEX_FIELDS + 1) * TB_SYMBOL_WINDOW_SUMMARY_BYTES,
    MERGED_MAX = MERGED_HEADER + TB_SYMBOL_WINDOW_ROWS * MERGED_ROW_MAX
};

typedef struct {
    TbSymbolSearch_t *search;
    size_t            cursor;
} MergeMember_t;

typedef struct {
    size_t             member;
    size_t             ordinal;
    size_t             offset;
    TbSymbolRecordId_t identity;
} MergeRow_t;

typedef enum {
    MERGE_SEARCH,
    MERGE_SELECT,
    MERGE_COMPARE,
    MERGE_EMIT,
    MERGE_ALLOCATE,
    MERGE_WINDOW,
    MERGE_COPY,
    MERGE_DECODE_COPY,
    MERGE_DECODE_ROW,
    MERGE_DONE
} MergePhase_e;

struct tb_symbol_merged {
    TbSymbolBudget_t       *account;
    TbSymbolMergedRequest_t request;
    TbSymbolMergedView_t    view;
    MergeMember_t          *members;
    MergeRow_t              rows[TB_SYMBOL_WINDOW_ROWS];
    TbSymbolOrder_t         comparison;
    TbSymbolWindow_t       *window;
    const unsigned char    *input;
    unsigned char          *payload;
    TbSha256_t              hash;
    size_t                  allocation;
    size_t                  bytes;
    size_t                  cursor;
    size_t                  scan;
    size_t                  best;
    size_t                  selected;
    size_t                  offset;
    size_t                  checked;
    size_t                  retiring;
    uint64_t                ordinal;
    uint64_t                progress;
    MergePhase_e            phase;
    TbSymbolOutcome_e       outcome;
};

_Static_assert(sizeof(TbSymbolMerged_t) + MERGED_MAX <= TB_SYMBOL_WINDOW_BYTES,
               "Combined window representation fits fixed ownership ceiling");

static bool identity_valid(TbSymbolWorkIdentity_t identity)
{
    return identity.request && identity.consumer && identity.revision && identity.generation;
}


static void *allocate(TbSymbolBudget_t *account, size_t bytes)
{
    if (!tb_symbol_budget_reserve(account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(account, bytes);

    return result;
}


TbSymbolMerged_t *tb_symbol_merged_build(TbSymbolMergedRequest_t request, TbSymbolBudget_t *account)
{
    if (!account || (request.count && !request.indexes) || !identity_valid(request.query) ||
        !tb_symbol_pattern_ready(request.search.name) ||
        (request.search.source_path && !tb_symbol_pattern_ready(request.search.source_path)) ||
        request.count > (SIZE_MAX - sizeof(TbSymbolMerged_t)) / sizeof(MergeMember_t)) {
        return NULL;
    }

    size_t            bytes  = sizeof(TbSymbolMerged_t) + request.count * sizeof(MergeMember_t);
    TbSymbolMerged_t *merged = allocate(account, bytes);
    if (!merged)
        return NULL;

    merged->members    = (MergeMember_t *)(merged + 1);
    merged->account    = account;
    merged->allocation = bytes;
    merged->request    = request;
    merged->view.query = request.query;
    merged->view.begin = request.begin;
    merged->bytes      = MERGED_HEADER;
    (void)tb_sha256_init(&merged->hash);

    return merged;
}


static bool header(TbSymbolMerged_t *merged)
{
    const unsigned char *data = merged->input;
    if (memcmp(data, merged_magic, sizeof(merged_magic)) != 0 ||
        tb_symbol_protocol_get(data + 8, 8) != merged->bytes)
        return false;
    if (tb_symbol_protocol_get(data + 4, 4) != 1) {
        merged->outcome = TB_SYMBOL_UNSUPPORTED;
        return false;
    }

    merged->view.query = (TbSymbolWorkIdentity_t) {
        .request    = tb_symbol_protocol_get(data + 16, 8),
        .consumer   = tb_symbol_protocol_get(data + 24, 8),
        .revision   = tb_symbol_protocol_get(data + 32, 8),
        .generation = tb_symbol_protocol_get(data + 40, 8)
    };
    merged->view.total = tb_symbol_protocol_get(data + 48, 8);
    merged->view.begin = tb_symbol_protocol_get(data + 56, 8);
    merged->view.end   = tb_symbol_protocol_get(data + 64, 8);
    memcpy(merged->view.sequence, data + 72, TB_SHA256_DIGEST_BYTES);
    uint64_t total = merged->view.total;
    uint64_t begin = merged->view.begin;
    if (!identity_valid(merged->view.query) || begin % TB_SYMBOL_WINDOW_ROWS ||
        (total ? begin >= total : begin != 0)) {
        return false;
    }

    uint64_t remaining = total - begin;
    uint64_t count     = remaining < TB_SYMBOL_WINDOW_ROWS ? remaining : TB_SYMBOL_WINDOW_ROWS;
    return merged->view.end == begin + count;
}


TbSymbolMerged_t *tb_symbol_merged_decode(const void *payload, size_t bytes, TbSymbolBudget_t *account)
{
    if (!payload || !account || bytes < MERGED_HEADER || bytes > MERGED_MAX)
        return NULL;

    TbSymbolMerged_t *merged = allocate(account, sizeof(*merged));
    if (!merged)
        return NULL;

    merged->account    = account;
    merged->allocation = sizeof(*merged);
    merged->input      = payload;
    merged->bytes      = bytes;
    if (!header(merged)) {
        if (merged->outcome == TB_SYMBOL_PENDING)
            merged->outcome = TB_SYMBOL_MALFORMED;
    } else {
        merged->selected = (size_t)(merged->view.end - merged->view.begin);
        merged->phase    = MERGE_ALLOCATE;
    }

    return merged;
}


static void search_step(TbSymbolMerged_t *merged)
{
    if (merged->cursor == merged->request.count) {
        if (merged->view.begin % TB_SYMBOL_WINDOW_ROWS ||
            (merged->view.total ? merged->view.begin >= merged->view.total : merged->view.begin != 0)) {
            merged->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        uint64_t remaining = merged->view.total - merged->view.begin;
        merged->view.end =
            merged->view.begin + (remaining < TB_SYMBOL_WINDOW_ROWS ? remaining : TB_SYMBOL_WINDOW_ROWS);
        merged->phase = MERGE_SELECT;
        merged->scan  = 0;
        merged->best  = SIZE_MAX;
        return;
    }

    MergeMember_t *member = &merged->members[merged->cursor];
    if (!member->search) {
        member->search = tb_symbol_search_create(merged->request.indexes[merged->cursor],
                                                 merged->request.search, merged->account);
        if (!member->search)
            merged->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }

    TbSymbolOutcome_e outcome = tb_symbol_search_step(member->search, 256);
    if (outcome == TB_SYMBOL_SUCCESS) {
        size_t count = tb_symbol_search_count(member->search);
        if (count > UINT64_MAX - merged->view.total)
            merged->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        else {
            merged->view.total += count;
            ++merged->cursor;
        }
    } else if (outcome != TB_SYMBOL_PENDING) {
        merged->outcome = outcome;
    }
}


static void select_step(TbSymbolMerged_t *merged)
{
    if (merged->scan == merged->request.count) {
        if (merged->best != SIZE_MAX) {
            merged->phase = MERGE_EMIT;
            return;
        }
        if (merged->ordinal != merged->view.total ||
            !tb_sha256_final(&merged->hash, merged->hash.length, merged->view.sequence)) {
            merged->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
            return;
        }
        merged->phase  = MERGE_ALLOCATE;
        merged->cursor = 0;
        return;
    }

    MergeMember_t *member = &merged->members[merged->scan];
    if (member->cursor == tb_symbol_search_count(member->search)) {
        ++merged->scan;
    } else if (merged->best == SIZE_MAX) {
        merged->best = merged->scan++;
    } else {
        merged->comparison = (TbSymbolOrder_t) {0};
        merged->phase      = MERGE_COMPARE;
    }
}


static void compare_step(TbSymbolMerged_t *merged)
{
    TbSymbolIndexRecord_t a;
    TbSymbolIndexRecord_t b;
    unsigned              matched;
    MergeMember_t        *left  = &merged->members[merged->best];
    MergeMember_t        *right = &merged->members[merged->scan];
    if (!tb_symbol_search_record(left->search, left->cursor, &a, &matched) ||
        !tb_symbol_search_record(right->search, right->cursor, &b, &matched)) {
        merged->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        return;
    }

    int order;
    if (!tb_symbol_order_step(&merged->comparison, &a, &b, 2048, &order))
        return;
    if (order > 0)
        merged->best = merged->scan;
    ++merged->scan;
    merged->phase = MERGE_SELECT;
}


static size_t summary(size_t bytes)
{
    return bytes < TB_SYMBOL_WINDOW_SUMMARY_BYTES ? bytes : TB_SYMBOL_WINDOW_SUMMARY_BYTES;
}


static void emit_step(TbSymbolMerged_t *merged)
{
    MergeMember_t            *member = &merged->members[merged->best];
    TbSymbolIndexRecord_t     record;
    TbSymbolArtifactCapture_t capture;
    TbSymbolCompanionOrigin_e origin;
    TbSymbolMatchText_t       path;
    unsigned                  matched;
    if (!tb_symbol_search_record(member->search, member->cursor, &record, &matched) ||
        !tb_symbol_search_scope(member->search, &capture, &origin, &path)) {
        merged->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        return;
    }

    unsigned char identity[64];
    uint64_t      fields[] = {
        merged->best,
        capture.context,
        record.identity.content_id,
        record.identity.kind,
        record.identity.section_index,
        record.identity.unit_offset,
        record.identity.record_offset,
        matched
    };
    for (unsigned i = 0; i < 8; ++i)
        tb_symbol_protocol_put(identity + (size_t)i * 8, fields[i], 8);
    if (!tb_sha256_update(&merged->hash, identity, sizeof(identity))) {
        merged->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }

    if (merged->ordinal >= merged->view.begin && merged->ordinal < merged->view.end) {
        if (merged->selected == TB_SYMBOL_WINDOW_ROWS) {
            merged->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        merged->rows[merged->selected++] =
            (MergeRow_t) {
                .member  = merged->best,
                .ordinal = member->cursor,
                .offset  = merged->bytes
            };
        merged->bytes +=
            16 + TB_SYMBOL_WINDOW_HEADER_BYTES + TB_SYMBOL_WINDOW_ROW_BYTES + summary(path.bytes);
        for (unsigned i = 0; i < TB_SYMBOL_INDEX_FIELDS; ++i)
            merged->bytes += summary(record.fields[i].text.bytes);
    }
    ++member->cursor;
    ++merged->ordinal;
    merged->scan  = 0;
    merged->best  = SIZE_MAX;
    merged->phase = MERGE_SELECT;
}


static void allocate_payload(TbSymbolMerged_t *merged)
{
    if (merged->bytes > MERGED_MAX) {
        merged->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    merged->payload = allocate(merged->account, merged->bytes);
    if (!merged->payload) {
        merged->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    merged->allocation += merged->bytes;
    merged->offset      = 0;
    if (merged->input) {
        merged->phase = MERGE_DECODE_COPY;
        return;
    }

    memcpy(merged->payload, merged_magic, sizeof(merged_magic));
    tb_symbol_protocol_put(merged->payload + 4, 1, 4);
    uint64_t fields[] = {
        merged->bytes,
        merged->view.query.request,
        merged->view.query.consumer,
        merged->view.query.revision,
        merged->view.query.generation,
        merged->view.total,
        merged->view.begin,
        merged->view.end
    };
    for (size_t i = 0; i < 8; ++i)
        tb_symbol_protocol_put(merged->payload + 8 + i * 8, fields[i], 8);
    memcpy(merged->payload + 72, merged->view.sequence, TB_SHA256_DIGEST_BYTES);
    merged->phase = MERGE_WINDOW;
}


static void window_step(TbSymbolMerged_t *merged)
{
    if (merged->cursor == merged->selected) {
        merged->phase   = MERGE_DONE;
        merged->outcome = TB_SYMBOL_SUCCESS;
        return;
    }
    MergeRow_t *row = &merged->rows[merged->cursor];
    if (!merged->window) {
        merged->window = tb_symbol_window_build_singleton(merged->members[row->member].search,
                                                          merged->view.query, row->ordinal, merged->account);
        if (!merged->window)
            merged->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }

    TbSymbolOutcome_e outcome = tb_symbol_window_step(merged->window);
    if (outcome == TB_SYMBOL_SUCCESS)
        merged->phase = MERGE_COPY;
    else if (outcome != TB_SYMBOL_PENDING)
        merged->outcome = outcome;
}


static void copy_window(TbSymbolMerged_t *merged)
{
    TbSymbolMatchText_t payload;
    MergeRow_t         *row = &merged->rows[merged->cursor];
    if (!tb_symbol_window_payload(merged->window, &payload) || row->offset > merged->bytes ||
        payload.bytes > merged->bytes - row->offset || 16 > merged->bytes - row->offset - payload.bytes) {
        merged->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    unsigned char *output = merged->payload + row->offset;
    tb_symbol_protocol_put(output, row->member, 8);
    tb_symbol_protocol_put(output + 8, payload.bytes, 8);
    memcpy(output + 16, payload.data, payload.bytes);
    tb_symbol_window_destroy(merged->window);
    merged->window = NULL;
    ++merged->cursor;
    merged->phase = MERGE_WINDOW;
}


static bool owned_row(const TbSymbolMerged_t *merged, size_t ordinal, size_t *member,
                      TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row);


static void decode_row(TbSymbolMerged_t *merged)
{
    if (merged->cursor == merged->selected) {
        if (merged->offset != merged->bytes)
            merged->outcome = TB_SYMBOL_MALFORMED;
        else {
            merged->outcome = TB_SYMBOL_SUCCESS;
            merged->phase   = MERGE_DONE;
        }
        return;
    }
    if (merged->offset > merged->bytes || merged->bytes - merged->offset < 16) {
        merged->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    const unsigned char *input  = merged->payload + merged->offset;
    uint64_t             member = tb_symbol_protocol_get(input, 8);
    uint64_t             bytes  = tb_symbol_protocol_get(input + 8, 8);
    TbSymbolWindowView_t view;
    TbSymbolWindowRow_t  row;
    if (member > SIZE_MAX || bytes > merged->bytes - merged->offset - 16 ||
        !tb_symbol_window_singleton(input + 16, (size_t)bytes, &view, &row) ||
        view.cursor.query.request != merged->view.query.request ||
        view.cursor.query.consumer != merged->view.query.consumer ||
        view.cursor.query.revision != merged->view.query.revision ||
        view.cursor.query.generation != merged->view.query.generation) {
        merged->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (merged->checked < merged->cursor) {
        const MergeRow_t *prior = &merged->rows[merged->checked++];
        if (prior->member == member && tb_symbol_record_equal(&prior->identity, &row.identity))
            merged->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    merged->rows[merged->cursor++] =
        (MergeRow_t) {
            .member   = (size_t)member,
            .offset   = merged->offset,
            .identity = row.identity
        };
    merged->offset  += 16 + (size_t)bytes;
    merged->checked  = 0;
}


TbSymbolOutcome_e tb_symbol_merged_step(TbSymbolMerged_t *merged)
{
    if (!merged)
        return TB_SYMBOL_MALFORMED;
    if (merged->outcome != TB_SYMBOL_PENDING)
        return merged->outcome;

    switch (merged->phase) {
    case MERGE_SEARCH:
        search_step(merged);
        break;
    case MERGE_SELECT:
        select_step(merged);
        break;
    case MERGE_COMPARE:
        compare_step(merged);
        break;
    case MERGE_EMIT:
        emit_step(merged);
        break;
    case MERGE_ALLOCATE:
        allocate_payload(merged);
        break;
    case MERGE_WINDOW:
        window_step(merged);
        break;
    case MERGE_COPY:
        copy_window(merged);
        break;
    case MERGE_DECODE_COPY: {
        size_t count = merged->bytes - merged->offset;
        if (count > 2048)
            count = 2048;
        memcpy(merged->payload + merged->offset, merged->input + merged->offset, count);
        merged->offset += count;
        if (merged->offset == merged->bytes) {
            merged->input  = NULL;
            merged->offset = MERGED_HEADER;
            merged->phase  = MERGE_DECODE_ROW;
        }
        break;
    }
    case MERGE_DECODE_ROW:
        decode_row(merged);
        break;
    case MERGE_DONE:
        break;
    }
    ++merged->progress;

    return merged->outcome;
}


bool tb_symbol_merged_view(const TbSymbolMerged_t *merged, TbSymbolMergedView_t *view)
{
    if (!merged || !view || merged->outcome != TB_SYMBOL_SUCCESS)
        return false;

    *view = merged->view;

    return true;
}


static bool owned_row(const TbSymbolMerged_t *merged, size_t ordinal, size_t *member,
                      TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row)
{
    if (!merged || !member || !scope || !row || ordinal >= merged->cursor || !merged->payload)
        return false;

    const unsigned char *input = merged->payload + merged->rows[ordinal].offset;
    uint64_t             bytes = tb_symbol_protocol_get(input + 8, 8);
    uint64_t             which = tb_symbol_protocol_get(input, 8);
    if (which > SIZE_MAX || !tb_symbol_window_singleton(input + 16, (size_t)bytes, scope, row))
        return false;

    *member = (size_t)which;

    return true;
}


bool tb_symbol_merged_row(const TbSymbolMerged_t *merged, size_t ordinal, size_t *member,
                          TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row)
{
    return merged && merged->outcome == TB_SYMBOL_SUCCESS && owned_row(merged, ordinal, member, scope, row);
}


bool tb_symbol_merged_payload(const TbSymbolMerged_t *merged, TbSymbolMatchText_t *payload)
{
    if (!merged || !payload || merged->outcome != TB_SYMBOL_SUCCESS)
        return false;

    *payload = (TbSymbolMatchText_t) {
        .data  = merged->payload,
        .bytes = merged->bytes
    };

    return true;
}


uint64_t tb_symbol_merged_progress(const TbSymbolMerged_t *merged)
{
    return merged ? merged->progress : 0;
}


bool tb_symbol_merged_discard(TbSymbolMerged_t *merged)
{
    if (!merged)
        return true;

    merged->outcome = TB_SYMBOL_CANCELLED;
    if (merged->window) {
        tb_symbol_window_destroy(merged->window);
        merged->window = NULL;
        return false;
    }
    if (merged->members && merged->retiring < merged->request.count) {
        tb_symbol_search_destroy(merged->members[merged->retiring++].search);
        return false;
    }
    if (merged->members) {
        merged->members = NULL;
        merged->cursor  = 0;
        return false;
    }

    TbSymbolBudget_t *account = merged->account;
    size_t            bytes   = merged->allocation;
    free(merged->payload);
    free(merged);
    (void)tb_symbol_budget_release(account, bytes);

    return true;
}
