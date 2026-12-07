#include "symbol/window.h"
#include "../support/check.h"

#include <stdio.h>
#include <string.h>

static unsigned allocation;
static unsigned fail_at;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__wrap_malloc(size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);

void *__wrap_malloc(size_t bytes)
{
    return ++allocation == fail_at ? NULL : __real_malloc(bytes);
}


void *__wrap_calloc(size_t count, size_t bytes)
{
    return ++allocation == fail_at ? NULL : __real_calloc(count, bytes);
}


typedef struct {
    TbSymbolBudget_t      account;
    TbSymbolIndexRecord_t*records;
    unsigned char        *text;
    TbSymbolPattern_t    *pattern;
    TbSymbolIndex_t      *index;
    TbSymbolSearch_t     *search;
    size_t                count;
} Fixture_t;

static TbSymbolWorkIdentity_t query_identity(void)
{
    return (TbSymbolWorkIdentity_t) {
        .request    = 71,
        .consumer   = 19,
        .revision   = 3,
        .generation = 5
    };
}


static Fixture_t *fixture(size_t count, bool reverse, bool varied)
{
    Fixture_t *result = calloc(1, sizeof(*result));
    CHECK(result && tb_symbol_budget_init(&result->account, 32 * 1024 * 1024));
    result->count   = count;
    result->records = count ? calloc(count, sizeof(*result->records)) : NULL;
    result->text    = malloc(4097);
    CHECK((!count || result->records) && result->text);
    for (size_t i = 0; i < 4097; ++i)
        result->text[i] = (unsigned char)(i % 256);

    for (size_t i = 0; i < count; ++i) {
        TbSymbolIndexRecord_t *record = &result->records[i];
        *record = (TbSymbolIndexRecord_t) {
            .identity = {
                .content_id    = 13,
                .kind          = TB_SYMBOL_RECORD_DIE,
                .section_index = 2,
                .unit_offset   = 7,
                .record_offset = 8 + (reverse ? count - i - 1 : i)
            },
            .kind       = TB_SYMBOL_ENTITY_FUNCTION,
            .role       = TB_SYMBOL_ROLE_DEFINITION,
            .line       = 0,
            .column     = 0,
            .has_line   = true,
            .has_column = true
        };
        for (unsigned field = 0; field < TB_SYMBOL_INDEX_FIELDS; ++field) {
            record->fields[field] = (TbSymbolIndexText_t) {
                .text = {
                    .data  = result->text,
                    .bytes = 4097
                },
                .available = true
            };
        }
        if (varied) {
            record->kind = i % 2 ? TB_SYMBOL_ENTITY_DATA : TB_SYMBOL_ENTITY_FUNCTION;
            record->role = i % 3 ? TB_SYMBOL_ROLE_DEFINITION : TB_SYMBOL_ROLE_DECLARATION;
            record->identity.kind = (TbSymbolRecordKind_e)(1 + i % 3);
            if (record->identity.kind != TB_SYMBOL_RECORD_DIE)
                record->identity.unit_offset = 0;
            record->has_line = i % 4 != 0;
            record->has_column = i % 5 != 0;
            record->line = record->has_line ? i : 0;
            record->column = record->has_column ? i : 0;
            record->fields[TB_SYMBOL_INDEX_LINKAGE] = (TbSymbolIndexText_t) {0};
            record->fields[TB_SYMBOL_INDEX_QUALIFIED].text.bytes = i % 258;
            record->fields[TB_SYMBOL_INDEX_SOURCE_PATH].text.bytes = i % 3 ? 0 : 257;
        }
    }

    TbSymbolIndexRequest_t request = {
        .capture = {
            .context          = 11,
            .revision         = 2,
            .content          = 13,
            .content_revision = 1,
            .slot             = 17,
            .backing = {
                .key = {
                    .device = 5,
                    .inode  = 6
                },
                .bytes = 123456
            }
        },
        .origin = TB_SYMBOL_COMPANION_ORIGIN_COMPANION,
        .origin_path = {
            .data  = result->text,
            .bytes = varied ? 0 : 4097
        },
        .records      = result->records,
        .count        = count,
        .record_limit = count ? count : 1
    };
    result->index = tb_symbol_index_create(request, &result->account);
    CHECK(result->index);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 2000000 && outcome == TB_SYMBOL_PENDING; ++i)
        outcome = tb_symbol_index_step(result->index, 512);
    CHECK(outcome == TB_SYMBOL_SUCCESS);

    result->pattern = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .mode = TB_SYMBOL_MATCH_SUBSTRING
    }, &result->account);
    CHECK(result->pattern);
    while (tb_symbol_pattern_step(result->pattern, 256) == TB_SYMBOL_PENDING) {}
    CHECK(tb_symbol_pattern_ready(result->pattern));

    TbSymbolSearchRequest_t selection;
    tb_symbol_search_defaults(&selection);
    selection.name       = result->pattern;
    selection.provenance = 7;
    selection.roles      = 3;
    result->search = tb_symbol_search_create(result->index, selection, &result->account);
    CHECK(result->search);
    outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 100000 && outcome == TB_SYMBOL_PENDING; ++i)
        outcome = tb_symbol_search_step(result->search, 256);
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_search_count(result->search) == count);

    return result;
}


static void fixture_destroy(Fixture_t *value)
{
    tb_symbol_search_destroy(value->search);
    tb_symbol_index_destroy(value->index);
    tb_symbol_pattern_destroy(value->pattern);
    CHECK(value->account.used == 0);
    free(value->text);
    free(value->records);
    free(value);
}


static TbSymbolOutcome_e finish(TbSymbolWindow_t *window)
{
    CHECK(window && !tb_symbol_window_ready(window));
    TbSymbolWindowView_t view = {
        .cursor = {
            .total = 123
        }
    };
    TbSymbolWindowRow_t row = {
        .line = 123
    };
    TbSymbolMatchText_t payload = {
        .bytes = 123
    };
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 1000 && outcome == TB_SYMBOL_PENDING; ++i) {
        CHECK(!tb_symbol_window_view(window, &view) && view.cursor.total == 123);
        CHECK(!tb_symbol_window_row(window, 0, &row) && row.line == 123);
        CHECK(!tb_symbol_window_payload(window, &payload) && payload.bytes == 123);
        uint64_t progress = tb_symbol_window_progress(window);
        outcome = tb_symbol_window_step(window);
        CHECK(tb_symbol_window_progress(window) == progress + 1);
    }
    CHECK(outcome != TB_SYMBOL_PENDING);
    uint64_t progress = tb_symbol_window_progress(window);
    CHECK(tb_symbol_window_step(window) == outcome && tb_symbol_window_progress(window) == progress);

    return outcome;
}


static TbSymbolWindow_t *build(Fixture_t *value, uint64_t begin, TbSymbolBudget_t *account)
{
    TbSymbolWindow_t *window = tb_symbol_window_build(value->search, query_identity(), begin, account);
    CHECK(finish(window) == TB_SYMBOL_SUCCESS);

    return window;
}


static void check_text(TbSymbolWindowText_t field, TbSymbolIndexText_t expected)
{
    size_t length = expected.text.bytes < 256 ? expected.text.bytes : 256;
    CHECK(field.available == expected.available && field.original_bytes == expected.text.bytes);
    CHECK(field.truncated == (expected.text.bytes > 256) && field.text.bytes == length);
    CHECK(length ? memcmp(field.text.data, expected.text.data, length) == 0 : field.text.data == NULL);
}


static void check_rows(TbSymbolWindow_t *window, const Fixture_t *value, size_t begin, size_t end)
{
    TbSymbolWindowView_t view;
    CHECK(tb_symbol_window_view(window, &view));
    CHECK(view.cursor.begin == begin && view.cursor.end == end && view.cursor.total == value->count);
    CHECK(view.cursor.query.request == 71 && view.cursor.query.consumer == 19 &&
          view.cursor.query.revision == 3 && view.cursor.query.generation == 5);
    CHECK(view.cursor.capture.context == 11 && view.cursor.capture.revision == 2 &&
          view.cursor.capture.content == 13 && view.cursor.capture.content_revision == 1 &&
          view.cursor.capture.slot == 17 && view.cursor.capture.backing.key.device == 5 &&
          view.cursor.capture.backing.key.inode == 6 && view.cursor.capture.backing.bytes == 123456);
    CHECK(view.cursor.origin == TB_SYMBOL_COMPANION_ORIGIN_COMPANION);

    for (size_t i = begin; i < end; ++i) {
        TbSymbolWindowRow_t row;
        TbSymbolIndexRecord_t expected;
        unsigned matched;
        CHECK(tb_symbol_search_record(value->search, i, &expected, &matched));
        CHECK(tb_symbol_window_row(window, i - begin, &row));
        CHECK(tb_symbol_record_equal(&row.identity, &expected.identity));
        CHECK(row.kind == expected.kind && row.role == expected.role && row.matched_fields == matched);
        CHECK(row.line == expected.line && row.column == expected.column &&
              row.has_line == expected.has_line && row.has_column == expected.has_column);
        for (unsigned f = 0; f < TB_SYMBOL_INDEX_FIELDS; ++f)
            check_text(row.fields[f], expected.fields[f]);
    }
    CHECK(!tb_symbol_window_row(window, end - begin, &(TbSymbolWindowRow_t) {0}));
}


static void windows(void)
{
    Fixture_t *value = fixture(600, true, false);
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 4 * 1024 * 1024));
    TbSymbolWindow_t *saved[3];
    TbSymbolMatchText_t payloads[3];
    for (unsigned i = 0; i < 3; ++i) {
        size_t begin = i * 256;
        size_t end = begin + (600 - begin < 256 ? 600 - begin : 256);
        saved[i] = build(value, begin, &account);
        check_rows(saved[i], value, begin, end);
        CHECK(tb_symbol_window_payload(saved[i], &payloads[i]));
        CHECK(payloads[i].bytes == 160 + 256 + (end - begin) * (128 + 4 * 256));
        CHECK(payloads[i].bytes <= TB_SYMBOL_WINDOW_BYTES);

        TbSymbolWindowView_t view;
        CHECK(tb_symbol_window_view(saved[i], &view));
        CHECK(view.origin_path.available && view.origin_path.truncated &&
              view.origin_path.original_bytes == 4097 && view.origin_path.text.bytes == 256);
        CHECK(memcmp(view.origin_path.text.data, value->text, 256) == 0);
        TbSymbolWindowCursor_t cursor = {
            .total = 123
        };
        CHECK(tb_symbol_window_adjacent(saved[i], true, &cursor) == (i < 2));
        if (i < 2)
            CHECK(cursor.begin == end && cursor.end == (i == 0 ? 512 : 600) && cursor.total == 600);
        else
            CHECK(cursor.total == 123);
        cursor.total = 123;
        CHECK(tb_symbol_window_adjacent(saved[i], false, &cursor) == (i != 0));
        if (i)
            CHECK(cursor.begin == begin - 256 && cursor.end == begin && cursor.total == 600);
        else
            CHECK(cursor.total == 123);
    }

    fixture_destroy(value);
    value = fixture(600, false, false);
    for (unsigned i = 0; i < 3; ++i) {
        TbSymbolWindow_t *reconstructed = build(value, i * 256, &account);
        TbSymbolMatchText_t payload;
        CHECK(tb_symbol_window_payload(reconstructed, &payload));
        CHECK(payload.bytes == payloads[i].bytes &&
              memcmp(payload.data, payloads[i].data, payload.bytes) == 0);
        tb_symbol_window_destroy(reconstructed);

        unsigned char *copy = malloc(payloads[i].bytes);
        CHECK(copy);
        memcpy(copy, payloads[i].data, payloads[i].bytes);
        TbSymbolWindow_t *decoded = tb_symbol_window_decode(copy, payloads[i].bytes, &account);
        CHECK(finish(decoded) == TB_SYMBOL_SUCCESS);
        memset(copy, 0, payloads[i].bytes);
        free(copy);
        check_rows(decoded, value, i * 256, i == 2 ? 600 : (i + 1) * 256);
        CHECK(tb_symbol_window_payload(decoded, &payload));
        CHECK(payload.bytes == payloads[i].bytes &&
              memcmp(payload.data, payloads[i].data, payload.bytes) == 0);
        CHECK(!tb_symbol_window_cancel(decoded));
        tb_symbol_window_destroy(decoded);
        tb_symbol_window_destroy(saved[i]);
    }
    fixture_destroy(value);
    CHECK(account.used == 0);
}


static uint64_t number(const unsigned char *bytes, unsigned width)
{
    uint64_t result = 0;
    for (unsigned i = 0; i < width; ++i)
        result = result * 256 + bytes[i];

    return result;
}


static void put(unsigned char *bytes, uint64_t value, unsigned width)
{
    for (unsigned i = width; i; --i) {
        bytes[i - 1] = (unsigned char)(value % 256);
        value /= 256;
    }
}


static void boundary_and_schema(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 2 * 1024 * 1024));
    const size_t counts[] = {0, 1, 255, 256, 257};
    for (size_t n = 0; n < sizeof(counts) / sizeof(counts[0]); ++n) {
        Fixture_t *value = fixture(counts[n], false, true);
        TbSymbolWindow_t *window = build(value, 0, &account);
        check_rows(window, value, 0, counts[n] < 256 ? counts[n] : 256);
        TbSymbolMatchText_t payload;
        CHECK(tb_symbol_window_payload(window, &payload));
        CHECK(memcmp(payload.data, "TBSW\0\0\0\2", 8) == 0);
        CHECK(number(payload.data + 8, 8) == payload.bytes && number(payload.data + 16, 8) == 71);
        CHECK(number(payload.data + 120, 8) == counts[n] && number(payload.data + 128, 8) == 0);
        CHECK(number(payload.data + 144, 8) == 0 && number(payload.data + 152, 4) == 0 &&
              number(payload.data + 156, 4) == 1);
        if (counts[n]) {
            TbSymbolWindowRow_t row;
            CHECK(tb_symbol_window_row(window, 0, &row));
            const unsigned char *first = payload.data + 160;
            CHECK(number(first, 4) == (uint64_t)row.identity.kind && number(first + 32, 8) ==
                  row.identity.record_offset && number(first + 72, 4) == 256 && number(first + 76, 4) == 3);
            CHECK(memcmp(first + 128, value->text, 256) == 0);
        }
        TbSymbolWindow_t *decoded = tb_symbol_window_decode(payload.data, payload.bytes, &account);
        CHECK(finish(decoded) == TB_SYMBOL_SUCCESS);
        check_rows(decoded, value, 0, counts[n] < 256 ? counts[n] : 256);
        tb_symbol_window_destroy(decoded);
        if (counts[n] == 257) {
            decoded = build(value, 256, &account);
            check_rows(decoded, value, 256, 257);
            tb_symbol_window_destroy(decoded);
        }
        CHECK(!tb_symbol_window_build(value->search, query_identity(), 1, &account));
        CHECK(!tb_symbol_window_build(value->search, query_identity(), UINT64_MAX, &account));
        TbSymbolWorkIdentity_t invalid = query_identity();
        invalid.generation = 0;
        CHECK(!tb_symbol_window_build(value->search, invalid, 0, &account));
        tb_symbol_window_destroy(window);
        fixture_destroy(value);
        CHECK(account.used == 0);
    }
}


static void matching_fields(void)
{
    Fixture_t *value = fixture(1, false, false);
    tb_symbol_search_destroy(value->search);
    tb_symbol_pattern_destroy(value->pattern);
    static const unsigned char needle[] = {0, 1};
    value->pattern = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .text = {
            .data  = needle,
            .bytes = sizeof(needle)
        },
        .mode = TB_SYMBOL_MATCH_PREFIX
    }, &value->account);
    CHECK(value->pattern && tb_symbol_pattern_step(value->pattern, 256) == TB_SYMBOL_SUCCESS);
    TbSymbolSearchRequest_t request;
    tb_symbol_search_defaults(&request);
    request.name = value->pattern;
    value->search = tb_symbol_search_create(value->index, request, &value->account);
    CHECK(value->search);
    while (tb_symbol_search_step(value->search, 256) == TB_SYMBOL_PENDING) {}
    CHECK(tb_symbol_search_ready(value->search) && tb_symbol_search_count(value->search) == 1);

    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, TB_SYMBOL_WINDOW_BYTES));
    TbSymbolWindow_t *window = build(value, 0, &account);
    TbSymbolWindowRow_t row;
    CHECK(tb_symbol_window_row(window, 0, &row) && row.matched_fields == 7);
    tb_symbol_window_destroy(window);
    fixture_destroy(value);
    CHECK(account.used == 0);
}


static TbSymbolOutcome_e decode_result(const void *payload, size_t bytes, TbSymbolBudget_t *account)
{
    TbSymbolWindow_t *window = tb_symbol_window_decode(payload, bytes, account);
    if (!window)
        return TB_SYMBOL_MALFORMED;

    TbSymbolOutcome_e outcome = finish(window);
    if (outcome != TB_SYMBOL_SUCCESS)
        CHECK(!tb_symbol_window_ready(window));
    tb_symbol_window_destroy(window);
    CHECK(account->used == 0);

    return outcome;
}


static void malformed(void)
{
    Fixture_t *value = fixture(3, false, false);
    TbSymbolBudget_t owner;
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&owner, TB_SYMBOL_WINDOW_BYTES));
    CHECK(tb_symbol_budget_init(&account, TB_SYMBOL_WINDOW_BYTES));
    TbSymbolWindow_t *window = build(value, 0, &owner);
    TbSymbolMatchText_t payload;
    CHECK(tb_symbol_window_payload(window, &payload));
    unsigned char *copy = malloc(payload.bytes + 1);
    CHECK(copy);

    for (size_t bytes = 0; bytes <= 160; ++bytes)
        CHECK(decode_result(payload.data, bytes, &account) == TB_SYMBOL_MALFORMED);
    const size_t row = 160 + 256;
    const struct {
        size_t   offset;
        unsigned width;
        uint64_t value;
    } changes[] = {
        {0, 1, 0}, {8, 8, 0}, {16, 8, 0}, {24, 8, 0}, {32, 8, 0}, {40, 8, 0},
        {48, 8, 0}, {56, 8, 0}, {64, 8, 0}, {72, 8, 0}, {80, 8, 0},
        {112, 4, 0}, {116, 4, 257}, {120, 8, 0}, {128, 8, 1}, {136, 8, 2},
        {144, 8, 0}, {152, 4, 257}, {156, 4, 1}, {156, 4, 7},
        {row, 4, 0}, {row, 4, UINT32_MAX}, {row + 4, 4, 0}, {row + 8, 4, 3},
        {row + 12, 4, 8}, {row + 16, 8, 0}, {row + 24, 8, UINT64_MAX},
        {row + 40, 8, 1}, {row + 48, 8, 1}, {row + 56, 4, 16}, {row + 60, 4, 0},
        {row + 64, 8, 0}, {row + 72, 4, 255}, {row + 76, 4, 0},
        {row + 76, 4, 2}, {row + 76, 4, 7}, {row + 120, 4, 257}
    };
    for (size_t i = 0; i < sizeof(changes) / sizeof(changes[0]); ++i) {
        memcpy(copy, payload.data, payload.bytes);
        put(copy + changes[i].offset, changes[i].value, changes[i].width);
        if (changes[i].offset == row + 40 || changes[i].offset == row + 48)
            put(copy + row + 56, 0, 4);
        CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_MALFORMED);
    }

    memcpy(copy, payload.data, payload.bytes);
    put(copy + 4, 3, 4);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_UNSUPPORTED);
    put(copy + 4, 1, 4);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_UNSUPPORTED);
    memcpy(copy, payload.data, payload.bytes);
    put(copy + row, TB_SYMBOL_RECORD_SYMTAB, 4);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_MALFORMED);
    memcpy(copy, payload.data, payload.bytes);
    const size_t stride = 128 + 4 * 256;
    memcpy(copy + row + stride, copy + row, stride);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_MALFORMED);
    memcpy(copy, payload.data, payload.bytes);
    put(copy + 8, payload.bytes + 1, 8);
    copy[payload.bytes] = 0;
    CHECK(decode_result(copy, payload.bytes + 1, &account) == TB_SYMBOL_MALFORMED);

    const size_t cuts[] = {416, 417, 543, 544, 545, 1567, 1568, 1569};
    for (size_t i = 0; i < sizeof(cuts) / sizeof(cuts[0]); ++i) {
        memcpy(copy, payload.data, payload.bytes);
        put(copy + 8, cuts[i], 8);
        CHECK(decode_result(copy, cuts[i], &account) == TB_SYMBOL_MALFORMED);
    }

    /* Explicitly absent fields cannot claim a matching name. */
    memcpy(copy, payload.data, payload.bytes);
    put(copy + row + 12, 1, 4);
    put(copy + row + 64, 0, 8);
    put(copy + row + 72, 0, 4);
    put(copy + row + 76, 0, 4);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_MALFORMED);

    /* Remote lengths and ordinals remain full-width; checked subtraction must
     * validate the last interval near UINT64_MAX without overflowing. */
    memcpy(copy, payload.data, payload.bytes);
    put(copy + row + 64, UINT64_MAX, 8);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_SUCCESS);
    memcpy(copy, payload.data, payload.bytes);
    put(copy + 120, UINT64_MAX, 8);
    put(copy + 128, UINT64_MAX - 255, 8);
    put(copy + 136, UINT64_MAX, 8);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_MALFORMED);
    put(copy + 120, UINT64_MAX - 252, 8);
    put(copy + 136, UINT64_MAX - 252, 8);
    CHECK(decode_result(copy, payload.bytes, &account) == TB_SYMBOL_SUCCESS);

    /* A valid byte mutation is legal display text. Every accepted mutation must
     * retain a complete, independently owned canonical frame. */
    unsigned seed = 11;
    for (unsigned trial = 0; trial < 400; ++trial) {
        memcpy(copy, payload.data, payload.bytes);
        seed = seed * 1664525U + 1013904223U;
        copy[seed % payload.bytes] ^= (unsigned char)(1U << (seed % 8));
        CHECK(decode_result(copy, payload.bytes, &account) != TB_SYMBOL_PENDING);
    }

    free(copy);
    tb_symbol_window_destroy(window);
    fixture_destroy(value);
    CHECK(owner.used == 0);
}


static void failures(void)
{
    Fixture_t *value = fixture(300, false, false);
    TbSymbolBudget_t owner;
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&owner, 2 * TB_SYMBOL_WINDOW_BYTES));
    CHECK(tb_symbol_budget_init(&account, TB_SYMBOL_WINDOW_BYTES));
    TbSymbolWindow_t *old = build(value, 0, &owner);
    TbSymbolMatchText_t old_payload;
    CHECK(tb_symbol_window_payload(old, &old_payload));
    size_t required = owner.used;
    CHECK(required > old_payload.bytes && required < TB_SYMBOL_WINDOW_BYTES);

    CHECK(tb_symbol_budget_init(&account, required));
    TbSymbolWindow_t *window = build(value, 0, &account);
    CHECK(account.used == required);
    tb_symbol_window_destroy(window);
    CHECK(account.used == 0 && tb_symbol_budget_init(&account, required - 1));
    window = tb_symbol_window_build(value->search, query_identity(), 0, &account);
    CHECK(finish(window) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_window_destroy(window);
    CHECK(account.used == 0);
    window = tb_symbol_window_decode(old_payload.data, old_payload.bytes, &account);
    CHECK(finish(window) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_window_destroy(window);
    CHECK(account.used == 0 && tb_symbol_budget_init(&account, required));
    window = tb_symbol_window_decode(old_payload.data, old_payload.bytes, &account);
    CHECK(finish(window) == TB_SYMBOL_SUCCESS && account.used == required);
    tb_symbol_window_destroy(window);
    CHECK(account.used == 0 && tb_symbol_budget_init(&account, required - old_payload.bytes - 1));
    CHECK(!tb_symbol_window_build(value->search, query_identity(), 0, &account));
    CHECK(!tb_symbol_window_decode(old_payload.data, old_payload.bytes, &account));
    CHECK(account.used == 0 && tb_symbol_budget_init(&account, TB_SYMBOL_WINDOW_BYTES));

    size_t old_used = owner.used;
    owner.limit = old_used + required - 1;
    window = tb_symbol_window_build(value->search, query_identity(), 0, &owner);
    CHECK(finish(window) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_window_destroy(window);
    CHECK(owner.used == old_used && tb_symbol_window_ready(old));
    owner.limit = 2 * TB_SYMBOL_WINDOW_BYTES;

    for (unsigned decoding = 0; decoding < 2; ++decoding) {
        for (unsigned fail = 1; fail <= 3; ++fail) {
            allocation = 0;
            fail_at = fail;
            window = decoding ? tb_symbol_window_decode(old_payload.data, old_payload.bytes, &account) :
                tb_symbol_window_build(value->search, query_identity(), 0, &account);
            if (fail == 1)
                CHECK(!window);
            else
                CHECK(finish(window) == (fail == 2 ? TB_SYMBOL_RESOURCE_FAILURE : TB_SYMBOL_SUCCESS));
            fail_at = 0;
            tb_symbol_window_destroy(window);
            CHECK(account.used == 0 && tb_symbol_window_ready(old));
        }
        const unsigned build_steps[] = {0, 1, 255, 256, 257, 258, 259, 300, 515};
        const unsigned decode_steps[] = {0, 1, 2, 3, 4, 130, 133, 300, 385};
        for (unsigned turn = 0; turn < sizeof(build_steps) / sizeof(build_steps[0]); ++turn) {
            window = decoding ? tb_symbol_window_decode(old_payload.data, old_payload.bytes, &account) :
                tb_symbol_window_build(value->search, query_identity(), 0, &account);
            CHECK(window);
            unsigned steps = decoding ? decode_steps[turn] : build_steps[turn];
            for (unsigned i = 0; i < steps; ++i)
                CHECK(tb_symbol_window_step(window) == TB_SYMBOL_PENDING);
            CHECK(tb_symbol_window_cancel(window) && !tb_symbol_window_cancel(window));
            CHECK(tb_symbol_window_step(window) == TB_SYMBOL_CANCELLED && !tb_symbol_window_ready(window));
            tb_symbol_window_destroy(window);
            CHECK(account.used == 0);
        }
    }

    /* Copy and origin ownership do not retain the source query, index or input. */
    fixture_destroy(value);
    TbSymbolWindowView_t view;
    CHECK(tb_symbol_window_view(old, &view) && view.cursor.total == 300);
    CHECK(view.origin_path.text.data[255] == 255);
    TbSymbolWindowRow_t row;
    CHECK(tb_symbol_window_row(old, 255, &row) && row.fields[0].text.data[255] == 255);
    tb_symbol_window_destroy(old);
    CHECK(owner.used == 0);
}


int main(void)
{
    windows();
    boundary_and_schema();
    matching_fields();
    malformed();
    failures();
    puts("symbol windows: ok");

    return EXIT_SUCCESS;
}
