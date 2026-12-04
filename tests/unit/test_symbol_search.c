#include "symbol/search.h"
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


static TbSymbolPattern_t *pattern(TbSymbolBudget_t *account, const void *text, size_t bytes,
    TbSymbolMatchMode_e mode, bool insensitive)
{
    TbSymbolPattern_t *result = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .text = {
            .data  = text,
            .bytes = bytes
        },
        .mode              = mode,
        .ascii_insensitive = insensitive
    }, account);
    CHECK(result && !tb_symbol_pattern_ready(result));
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; turn < 100000 && outcome == TB_SYMBOL_PENDING; ++turn) {
        uint64_t before = tb_symbol_pattern_progress(result);
        CHECK(tb_symbol_pattern_step(result, 0) == TB_SYMBOL_MALFORMED);
        CHECK(tb_symbol_pattern_progress(result) == before);
        outcome = tb_symbol_pattern_step(result, 7);
        CHECK(tb_symbol_pattern_progress(result) - before <= 7);
    }
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_pattern_ready(result));

    return result;
}


static unsigned char lower(unsigned char value, bool insensitive)
{
    return insensitive && value >= 65 && value <= 90 ? (unsigned char)(value + 32) : value;
}


static bool reference_match(const unsigned char *text, size_t bytes, const unsigned char *needle,
    size_t needle_bytes, TbSymbolMatchMode_e mode, bool insensitive)
{
    if (needle_bytes > bytes || (mode == TB_SYMBOL_MATCH_EXACT && needle_bytes != bytes))
        return false;

    size_t positions = mode == TB_SYMBOL_MATCH_SUBSTRING ? bytes - needle_bytes + 1 : 1;
    for (size_t start = 0; start < positions; ++start) {
        size_t matched = 0;
        while (matched < needle_bytes &&
               lower(text[start + matched], insensitive) == lower(needle[matched], insensitive)) {
            ++matched;
        }
        if (matched == needle_bytes)
            return true;
    }

    return false;
}


static void matching(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    unsigned seed = 7;
    static const unsigned char alphabet[] = {'a', 'b', 'A', 'B', 0, 0xc4, 0xff};
    for (unsigned trial = 0; trial < 1200; ++trial) {
        unsigned char text[19];
        unsigned char needle[9];
        size_t bytes = trial % 19;
        size_t length = trial % 9;
        for (size_t i = 0; i < sizeof(text) + sizeof(needle); ++i) {
            seed = seed * 1664525U + 1013904223U;
            if (i < sizeof(text))
                text[i] = alphabet[(seed >> 16U) % sizeof(alphabet)];
            else
                needle[i - sizeof(text)] = alphabet[(seed >> 16U) % sizeof(alphabet)];
        }
        if (trial % 5 == 0 && length <= bytes)
            memcpy(needle, text + bytes - length, length);
        TbSymbolMatchMode_e mode = (TbSymbolMatchMode_e)((trial / 9) % 3);
        bool insensitive = (trial & 1U) != 0;
        TbSymbolPattern_t *compiled = pattern(&account, needle, length, mode, insensitive);
        TbSymbolMatch_t cursor;
        CHECK(tb_symbol_match_init(&cursor, compiled, bytes));
        bool matched = true;
        if (bytes)
            CHECK(!tb_symbol_match_result(&cursor, &matched) && matched);
        size_t offset = 0;
        unsigned actions = 0;
        while (offset < bytes) {
            size_t slice = bytes - offset;
            if (slice > trial % 7 + 1)
                slice = trial % 7 + 1;
            size_t used = 999;
            CHECK(tb_symbol_match_feed(&cursor, (TbSymbolMatchText_t) {
                .data  = text + offset,
                .bytes = slice
            }, 1, &used) != TB_SYMBOL_MALFORMED);
            CHECK(used <= 1 && ++actions < 100);
            offset += used;
        }
        CHECK(tb_symbol_match_result(&cursor, &matched));
        CHECK(matched == reference_match(text, bytes, needle, length, mode, insensitive));
        tb_symbol_pattern_destroy(compiled);
        CHECK(account.used == 0);
    }

    TbSymbolPattern_t *compiled = pattern(&account, "aaaaab", 6, TB_SYMBOL_MATCH_SUBSTRING, false);
    TbSymbolMatch_t cursor;
    CHECK(tb_symbol_match_init(&cursor, compiled, 5));
    TbSymbolMatch_t before = cursor;
    size_t used = 123;
    CHECK(tb_symbol_match_feed(&cursor, (TbSymbolMatchText_t) {
        .data  = (const unsigned char *)"abcdef",
        .bytes = 6
    }, 1, &used) == TB_SYMBOL_MALFORMED);
    CHECK(used == 123 && memcmp(&before, &cursor, sizeof(cursor)) == 0);
    tb_symbol_pattern_destroy(compiled);
    CHECK(!account.used);
}


static TbSymbolIndexRecord_t record(uint64_t ordinal, const char *name)
{
    TbSymbolIndexRecord_t result = {
        .identity = {
            .content_id    = 31,
            .kind          = TB_SYMBOL_RECORD_DIE,
            .section_index = 2,
            .unit_offset   = 64,
            .record_offset = 128 + ordinal
        },
        .kind = TB_SYMBOL_ENTITY_DATA,
        .role = TB_SYMBOL_ROLE_DEFINITION
    };
    if (name) {
        result.fields[TB_SYMBOL_INDEX_NAME] = (TbSymbolIndexText_t) {
            .text = {
                .data  = (const unsigned char *)name,
                .bytes = strlen(name)
            },
            .available = true
        };
    }

    return result;
}


static TbSymbolIndexRequest_t request(const TbSymbolIndexRecord_t *records, size_t count)
{
    return (TbSymbolIndexRequest_t) {
        .capture = {
            .context          = 13,
            .revision         = 3,
            .content          = 31,
            .content_revision = 1,
            .slot             = 7
        },
        .origin       = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .origin_path = {
            .data  = (const unsigned char *)"/metadata/primary",
            .bytes = 17
        },
        .records      = records,
        .count        = count,
        .record_limit = count ? count : 1
    };
}


static TbSymbolOutcome_e build(TbSymbolIndex_t *index)
{
    CHECK(index && !tb_symbol_index_ready(index));
    TbSymbolIndexRecord_t untouched = record(999, "untouched");
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; turn < 1000000 && outcome == TB_SYMBOL_PENDING; ++turn) {
        CHECK(!tb_symbol_index_record(index, 0, &untouched));
        CHECK(untouched.identity.record_offset == 1127);
        uint64_t progress = tb_symbol_index_progress(index);
        CHECK(tb_symbol_index_step(index, 63) == TB_SYMBOL_MALFORMED);
        CHECK(tb_symbol_index_progress(index) == progress);
        outcome = tb_symbol_index_step(index, 64);
    }

    return outcome;
}


static TbSymbolSearch_t *search(TbSymbolIndex_t *index, TbSymbolSearchRequest_t input,
    TbSymbolBudget_t *account)
{
    TbSymbolSearch_t *query = tb_symbol_search_create(index, input, account);
    CHECK(query);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; turn < 1000000 && outcome == TB_SYMBOL_PENDING; ++turn) {
        TbSymbolSearchHit_t hit = {
            .ordinal = SIZE_MAX
        };
        CHECK(!tb_symbol_search_hit(query, 0, &hit) && hit.ordinal == SIZE_MAX);
        CHECK(tb_symbol_search_count(query) == 0);
        outcome = tb_symbol_search_step(query, 17);
    }
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_search_ready(query));
    CHECK(!tb_symbol_search_cancel(query));

    return query;
}


static void ordering_and_filters(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 2 * 1024 * 1024));
    TbSymbolIndexRecord_t records[600];
    char names[600][24];
    for (unsigned i = 0; i < 600; ++i) {
        CHECK(snprintf(names[i], sizeof(names[i]), "target_%03u", 599 - i) == 10);
        records[i] = record(i, names[i]);
        records[i].fields[TB_SYMBOL_INDEX_QUALIFIED] = records[i].fields[TB_SYMBOL_INDEX_NAME];
        records[i].fields[TB_SYMBOL_INDEX_SOURCE_PATH] = (TbSymbolIndexText_t) {
            .text = {
                .data  = (const unsigned char *)(i % 2 ? "/src/foo.c" : "/other/foo.c"),
                .bytes = i % 2 ? 10 : 12
            },
            .available = true
        };
        records[i].role = i % 3 ? TB_SYMBOL_ROLE_DEFINITION : TB_SYMBOL_ROLE_DECLARATION;
        records[i].kind = i % 2 ? TB_SYMBOL_ENTITY_FUNCTION : TB_SYMBOL_ENTITY_DATA;
    }
    TbSymbolIndex_t *index = tb_symbol_index_create(request(records, 600), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS && tb_symbol_index_count(index) == 600);
    for (unsigned i = 0; i < 600; ++i) {
        TbSymbolIndexRecord_t result;
        CHECK(tb_symbol_index_record(index, i, &result));
        CHECK(result.identity.record_offset == 128 + 599 - i);
    }

    TbSymbolPattern_t *empty = pattern(&account, NULL, 0, TB_SYMBOL_MATCH_SUBSTRING, false);
    TbSymbolPattern_t *name = pattern(&account, "TARGET_", 7, TB_SYMBOL_MATCH_PREFIX, true);
    TbSymbolPattern_t *path = pattern(&account, "/src/", 5, TB_SYMBOL_MATCH_PREFIX, false);
    TbSymbolSearchRequest_t input;
    tb_symbol_search_defaults(&input);
    input.name = name;
    TbSymbolSearch_t *query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 400);
    for (unsigned i = 0; i < 400; ++i) {
        TbSymbolSearchHit_t hit;
        CHECK(tb_symbol_search_hit(query, i, &hit));
        CHECK(hit.matched_fields == (TB_SYMBOL_SEARCH_NAME | TB_SYMBOL_SEARCH_QUALIFIED));
    }
    tb_symbol_search_destroy(query);
    input.source_path = path;
    query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 200);
    tb_symbol_search_destroy(query);
    input.roles |= TB_SYMBOL_SEARCH_DECLARATION;
    query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 300);
    tb_symbol_search_destroy(query);
    input.source_path = NULL;
    input.name = empty;
    query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 600);
    tb_symbol_search_destroy(query);
    input.origins = TB_SYMBOL_SEARCH_COMPANION;
    query = search(index, input, &account);
    CHECK(!tb_symbol_search_count(query));
    tb_symbol_search_destroy(query);
    input.origins = TB_SYMBOL_SEARCH_PRIMARY;
    input.kinds = TB_SYMBOL_SEARCH_FUNCTION;
    query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 300);
    tb_symbol_search_destroy(query);
    input.kinds = 0;
    query = search(index, input, &account);
    CHECK(!tb_symbol_search_count(query));
    tb_symbol_search_destroy(query);

    tb_symbol_pattern_destroy(path);
    tb_symbol_pattern_destroy(name);
    tb_symbol_pattern_destroy(empty);
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
}


static void full_bytes_and_missing(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    unsigned char names[3][4097];
    memset(names, 'a', sizeof(names));
    names[0][4096] = 'z';
    names[1][4096] = 'a';
    names[2][4096] = 'm';
    TbSymbolIndexRecord_t records[5];
    for (unsigned i = 0; i < 5; ++i) {
        records[i] = record(i, i == 3 ? "" : NULL);
        if (i < 3) {
            records[i].fields[TB_SYMBOL_INDEX_NAME] = (TbSymbolIndexText_t) {
                .text = {
                    .data  = names[i],
                    .bytes = sizeof(names[i])
                },
                .available = true
            };
        }
    }
    TbSymbolIndex_t *index = tb_symbol_index_create(request(records, 5), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS);
    unsigned expected[] = {3, 1, 2, 0, 4};
    for (unsigned i = 0; i < 5; ++i) {
        TbSymbolIndexRecord_t value;
        CHECK(tb_symbol_index_record(index, i, &value));
        CHECK(value.identity.record_offset == 128 + expected[i]);
    }
    memset(names, 0, sizeof(names));
    memset(records, 0, sizeof(records));
    TbSymbolPattern_t *needle = pattern(&account, "aaz", 3, TB_SYMBOL_MATCH_SUBSTRING, false);
    TbSymbolSearchRequest_t input;
    tb_symbol_search_defaults(&input);
    input.name = needle;
    TbSymbolSearch_t *query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 1);
    TbSymbolSearchHit_t hit;
    CHECK(tb_symbol_search_hit(query, 0, &hit) && hit.ordinal == 3);
    tb_symbol_search_destroy(query);
    tb_symbol_pattern_destroy(needle);
    needle = pattern(&account, NULL, 0, TB_SYMBOL_MATCH_EXACT, false);
    input.name = needle;
    query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 5);
    tb_symbol_search_destroy(query);
    input.source_path = needle;
    query = search(index, input, &account);
    CHECK(tb_symbol_search_count(query) == 0);
    tb_symbol_search_destroy(query);
    tb_symbol_pattern_destroy(needle);
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
}


static void provenance_ties(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    TbSymbolIndexRecord_t records[11];
    static const unsigned lines[] = {9, 8, 8, 8, 8, 0, 1, 1, 8, 8, 8};
    static const unsigned columns[] = {3, 3, 2, 2, 2, 2, 1, 1, 2, 0, 0};
    for (unsigned i = 0; i < 11; ++i) {
        records[i] = record(i, "same");
        records[i].line = lines[i];
        records[i].column = columns[i];
        records[i].has_line = lines[i] != 0;
        records[i].has_column = i != 10;
        records[i].kind = i == 3 || i == 4 || i == 8 || i == 9 ?
            TB_SYMBOL_ENTITY_FUNCTION : TB_SYMBOL_ENTITY_DATA;
        if (i != 7) {
            records[i].fields[TB_SYMBOL_INDEX_SOURCE_PATH] = (TbSymbolIndexText_t) {
                .text = {
                    .data  = (const unsigned char *)(i == 6 ? "/z.c" : "/a.c"),
                    .bytes = 4
                },
                .available = true
            };
        }
    }
    records[10].fields[TB_SYMBOL_INDEX_LINKAGE] = (TbSymbolIndexText_t) {
        .text = {
            .data  = (const unsigned char *)"_Zsame",
            .bytes = 6
        },
        .available = true
    };
    records[8].fields[TB_SYMBOL_INDEX_QUALIFIED] = records[8].fields[TB_SYMBOL_INDEX_NAME];
    records[8].fields[TB_SYMBOL_INDEX_NAME].text = (TbSymbolMatchText_t) {
        .data  = (const unsigned char *)"other",
        .bytes = 5
    };
    TbSymbolIndexRequest_t input = request(records, 11);
    input.origin = TB_SYMBOL_COMPANION_ORIGIN_COMPANION;
    TbSymbolIndex_t *index = tb_symbol_index_create(input, &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS);
    static const unsigned expected[] = {9, 3, 4, 8, 2, 1, 10, 0, 5, 6, 7};
    for (unsigned i = 0; i < 11; ++i) {
        TbSymbolIndexRecord_t value;
        CHECK(tb_symbol_index_record(index, i, &value));
        CHECK(value.identity.record_offset == 128 + expected[i]);
    }
    TbSymbolPattern_t *name = pattern(&account, "same", 4, TB_SYMBOL_MATCH_EXACT, false);
    TbSymbolSearchRequest_t filter;
    tb_symbol_search_defaults(&filter);
    filter.name = name;
    filter.origins = TB_SYMBOL_SEARCH_PRIMARY;
    TbSymbolSearch_t *query = search(index, filter, &account);
    CHECK(tb_symbol_search_count(query) == 0);
    tb_symbol_search_destroy(query);
    filter.origins = TB_SYMBOL_SEARCH_COMPANION;
    query = search(index, filter, &account);
    CHECK(tb_symbol_search_count(query) == 11);
    tb_symbol_search_destroy(query);
    tb_symbol_pattern_destroy(name);
    name = pattern(&account, "_Z", 2, TB_SYMBOL_MATCH_PREFIX, false);
    filter.name = name;
    query = search(index, filter, &account);
    CHECK(tb_symbol_search_count(query) == 1);
    TbSymbolSearchHit_t linkage;
    CHECK(tb_symbol_search_hit(query, 0, &linkage) && linkage.matched_fields == TB_SYMBOL_SEARCH_LINKAGE);
    tb_symbol_search_destroy(query);
    tb_symbol_pattern_destroy(name);
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
}


static void failures(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    TbSymbolIndexRecord_t records[] = {record(1, "one"), record(2, "two")};
    for (unsigned mode = 0; mode < 3; ++mode) {
        TbSymbolIndexRecord_t bad[] = {records[0], records[1]};
        if (!mode)
            bad[1].identity = bad[0].identity;
        else if (mode == 1)
            bad[1].identity.content_id = 99;
        else
            bad[1].fields[TB_SYMBOL_INDEX_LINKAGE].text.bytes = 1;
        TbSymbolIndex_t *index = tb_symbol_index_create(request(bad, 2), &account);
        CHECK(build(index) == TB_SYMBOL_MALFORMED && !tb_symbol_index_ready(index));
        tb_symbol_index_destroy(index);
        CHECK(!account.used);
    }
    for (unsigned failure = 1; failure <= 5; ++failure) {
        allocation = 0;
        fail_at = failure;
        TbSymbolIndex_t *index = tb_symbol_index_create(request(records, 2), &account);
        if (index) {
            TbSymbolOutcome_e outcome = build(index);
            CHECK(outcome == (failure <= 4 ? TB_SYMBOL_RESOURCE_FAILURE : TB_SYMBOL_SUCCESS));
        } else {
            CHECK(failure == 1);
        }
        fail_at = 0;
        tb_symbol_index_destroy(index);
        CHECK(!account.used);
    }
    for (unsigned failure = 1; failure <= 4; ++failure) {
        allocation = 0;
        fail_at = failure;
        TbSymbolPattern_t *compiled = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
            .text = {
                .data  = (const unsigned char *)"aaaab",
                .bytes = 5
            },
            .mode = TB_SYMBOL_MATCH_SUBSTRING
        }, &account);
        fail_at = 0;
        CHECK((compiled != NULL) == (failure == 4));
        tb_symbol_pattern_destroy(compiled);
        CHECK(!account.used);
    }
    TbSymbolIndex_t *index = tb_symbol_index_create(request(records, 2), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS);
    TbSymbolPattern_t *empty = pattern(&account, NULL, 0, TB_SYMBOL_MATCH_EXACT, false);
    TbSymbolSearchRequest_t input;
    tb_symbol_search_defaults(&input);
    input.name = empty;
    size_t stable = account.used;
    for (unsigned failure = 1; failure <= 3; ++failure) {
        allocation = 0;
        fail_at = failure;
        TbSymbolSearch_t *query = tb_symbol_search_create(index, input, &account);
        fail_at = 0;
        CHECK((query != NULL) == (failure == 3));
        if (query) {
            CHECK(tb_symbol_search_step(query, 1) == TB_SYMBOL_PENDING);
            CHECK(tb_symbol_search_cancel(query));
            CHECK(tb_symbol_search_step(query, 256) == TB_SYMBOL_CANCELLED);
            TbSymbolSearchHit_t hit;
            CHECK(!tb_symbol_search_hit(query, 0, &hit));
        }
        tb_symbol_search_destroy(query);
        CHECK(account.used == stable);
    }
    tb_symbol_pattern_destroy(empty);
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
    index = tb_symbol_index_create(request(NULL, 0), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS && !tb_symbol_index_count(index));
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
}


static void budget_boundaries(void)
{
    TbSymbolIndexRecord_t records[] = {record(1, "first"), record(2, "second")};
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    TbSymbolIndex_t *index = tb_symbol_index_create(request(records, 2), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS);
    size_t required = account.used;
    tb_symbol_index_destroy(index);
    CHECK(!account.used && tb_symbol_budget_init(&account, required - 1));
    index = tb_symbol_index_create(request(records, 2), &account);
    CHECK(build(index) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_index_destroy(index);
    CHECK(!account.used && tb_symbol_budget_init(&account, required));
    index = tb_symbol_index_create(request(records, 2), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS && account.used == required);
    tb_symbol_index_destroy(index);
    CHECK(!account.used && tb_symbol_budget_init(&account, 1024 * 1024));

    TbSymbolIndexRequest_t invalid = request(records, SIZE_MAX);
    CHECK(!tb_symbol_index_create(invalid, &account) && !account.used);
    CHECK(!tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .text = {
            .data  = (const unsigned char *)"x",
            .bytes = SIZE_MAX
        },
        .mode = TB_SYMBOL_MATCH_SUBSTRING
    }, &account) && !account.used);
    TbSymbolIndexRecord_t excessive = record(1, "x");
    excessive.fields[TB_SYMBOL_INDEX_NAME].text.bytes = SIZE_MAX;
    index = tb_symbol_index_create(request(&excessive, 1), &account);
    CHECK(build(index) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
    for (unsigned turns = 0; turns < 80; ++turns) {
        index = tb_symbol_index_create(request(records, 2), &account);
        CHECK(index);
        TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
        for (unsigned n = 0; n < turns && outcome == TB_SYMBOL_PENDING; ++n)
            outcome = tb_symbol_index_step(index, 64);
        tb_symbol_index_destroy(index);
        CHECK(!account.used);
    }
    index = tb_symbol_index_create(request(records, 2), &account);
    CHECK(build(index) == TB_SYMBOL_SUCCESS);
    TbSymbolPattern_t *empty = pattern(&account, NULL, 0, TB_SYMBOL_MATCH_SUBSTRING, false);
    TbSymbolSearchRequest_t filter;
    tb_symbol_search_defaults(&filter);
    filter.name = empty;
    size_t stable = account.used;
    TbSymbolSearch_t *query = tb_symbol_search_create(index, filter, &account);
    CHECK(query);
    required = account.used - stable;
    tb_symbol_search_destroy(query);
    TbSymbolBudget_t query_account;
    CHECK(tb_symbol_budget_init(&query_account, required - 1));
    CHECK(!tb_symbol_search_create(index, filter, &query_account) && !query_account.used);
    CHECK(tb_symbol_budget_init(&query_account, required));
    query = search(index, filter, &query_account);
    CHECK(tb_symbol_search_count(query) == 2 && query_account.used == required);
    tb_symbol_search_destroy(query);
    CHECK(!query_account.used);
    tb_symbol_pattern_destroy(empty);
    tb_symbol_index_destroy(index);
    CHECK(!account.used);
}


int main(void)
{
    matching();
    ordering_and_filters();
    full_bytes_and_missing();
    provenance_ties();
    failures();
    budget_boundaries();
    puts("PASS streaming binary matching, complete index ordering, filtered match plans"
         " and failure ownership");
    return 0;
}
