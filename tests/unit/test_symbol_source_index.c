#include "symbol/window.h"
#include "../support/check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long failure = -1;
static TbSymbolBudget_t *measuring;
static size_t peak;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__wrap_malloc(size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);

void *__wrap_malloc(size_t bytes)
{
    if (measuring && measuring->used > peak)
        peak = measuring->used;
    return failure >= 0 && failure-- == 0 ? NULL : __real_malloc(bytes);
}


void *__wrap_calloc(size_t count, size_t bytes)
{
    if (measuring && measuring->used > peak)
        peak = measuring->used;
    return failure >= 0 && failure-- == 0 ? NULL : __real_calloc(count, bytes);
}


static TbSymbolArtifactCapture_t capture(void)
{
    return (TbSymbolArtifactCapture_t) {
        .context          = 1,
        .revision         = 1,
        .content          = 1,
        .content_revision = 1,
        .slot             = 1
    };
}


static TbSymbolRecordId_t identity(uint64_t offset)
{
    return (TbSymbolRecordId_t) {
        .content_id    = 1,
        .kind          = TB_SYMBOL_RECORD_DIE,
        .section_index = 1,
        .unit_offset   = 0,
        .record_offset = offset
    };
}


static TbSymbolIndexText_t text(const char *bytes)
{
    return (TbSymbolIndexText_t) {
        .text = {
            .data  = (const unsigned char *)bytes,
            .bytes = strlen(bytes)
        },
        .available = true
    };
}


static TbSymbolOutcome_e drive(TbSymbolIndex_t *index)
{
    TbSymbolOutcome_e status = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; status == TB_SYMBOL_PENDING; ++turn) {
        CHECK(turn < 1000000 && !tb_symbol_index_ready(index));
        status = tb_symbol_index_step(index, 64);
    }
    return status;
}


static TbSymbolIndex_t *build(TbSymbolIndexRecord_t *records, size_t count, TbSymbolBudget_t *account)
{
    TbSymbolIndex_t *index = tb_symbol_index_create((TbSymbolIndexRequest_t) {
        .capture      = capture(),
        .origin       = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .records      = records,
        .count        = count,
        .record_limit = count ? count : 1
    }, account);
    CHECK(index && drive(index) == TB_SYMBOL_SUCCESS);
    return index;
}


static TbSymbolPattern_t *pattern(const char *input, TbSymbolMatchMode_e mode, TbSymbolBudget_t *account)
{
    TbSymbolPattern_t *value = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .text = {
            .data  = (const unsigned char *)input,
            .bytes = strlen(input)
        },
        .mode = mode
    }, account);
    CHECK(value);
    TbSymbolOutcome_e status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING)
        status = tb_symbol_pattern_step(value, 13);
    CHECK(status == TB_SYMBOL_SUCCESS);

    return value;
}


static void filter(const TbSymbolIndex_t *index, const char *path, TbSymbolMatchMode_e mode,
    size_t expected, TbSymbolBudget_t *account)
{
    size_t before = account->used;
    TbSymbolPattern_t *name = pattern("", TB_SYMBOL_MATCH_EXACT, account);
    TbSymbolPattern_t *source = path ? pattern(path, mode, account) : NULL;
    TbSymbolSearchRequest_t request;
    tb_symbol_search_defaults(&request);
    request.name = name;
    request.source_path = source;
    TbSymbolSearch_t *search = tb_symbol_search_create(index, request, account);
    CHECK(search);
    TbSymbolOutcome_e status = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; status == TB_SYMBOL_PENDING; ++turn) {
        CHECK(turn < 1000000);
        status = tb_symbol_search_step(search, 17);
    }
    CHECK(status == TB_SYMBOL_SUCCESS && tb_symbol_search_count(search) == expected);
    TbSymbolWindow_t *window = tb_symbol_window_build(search, (TbSymbolWorkIdentity_t) {
        .request    = 1,
        .consumer   = 1,
        .revision   = 1,
        .generation = 1
    }, 0, account);
    CHECK(window);
    status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING)
        status = tb_symbol_window_step(window);
    CHECK(status == TB_SYMBOL_SUCCESS);
    TbSymbolMatchText_t payload;
    CHECK(tb_symbol_window_payload(window, &payload));
    TbSymbolWindow_t *decoded = tb_symbol_window_decode(payload.data, payload.bytes, account);
    CHECK(decoded);
    status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING)
        status = tb_symbol_window_step(decoded);
    CHECK(status == TB_SYMBOL_SUCCESS);
    for (size_t i = 0; i < expected; ++i) {
        TbSymbolIndexRecord_t record;
        TbSymbolWindowRow_t row;
        unsigned matched;
        CHECK(tb_symbol_search_record(search, i, &record, &matched));
        CHECK(tb_symbol_window_row(decoded, i, &row));
        CHECK(tb_symbol_record_equal(&record.identity, &row.identity));
        CHECK(row.source_count == (record.source_count ? record.source_count :
            record.fields[TB_SYMBOL_INDEX_SOURCE_PATH].available ? 1U : 0U));
        CHECK(row.source_incomplete == record.source_incomplete &&
            row.source_ambiguous == record.source_ambiguous);
    }
    tb_symbol_window_destroy(decoded);
    tb_symbol_window_destroy(window);
    tb_symbol_search_destroy(search);
    tb_symbol_pattern_destroy(source);
    tb_symbol_pattern_destroy(name);
    CHECK(account->used == before);
}


static void alternatives(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 8 * 1024 * 1024));
    char first[] = "/alpha/file.c";
    char second[] = "/beta/file.c";
    TbSymbolIndexSource_t sources[] = {
        {
            .path       = text(first),
            .owner      = identity(20),
            .derivation = 0,
            .ambiguous  = true
        },
        {
            .path       = text(second),
            .owner      = identity(30),
            .derivation = 1,
            .ambiguous  = true
        },
        {
            .path       = text(second),
            .owner      = identity(40),
            .derivation = 0
        }
    };
    TbSymbolIndexRecord_t records[3] = {0};
    for (unsigned i = 0; i < 3; ++i) {
        records[i].identity = identity(i + 1);
        records[i].kind = TB_SYMBOL_ENTITY_DATA;
        records[i].role = TB_SYMBOL_ROLE_DEFINITION;
        records[i].fields[TB_SYMBOL_INDEX_NAME] = text("same");
    }
    records[0].sources = sources;
    records[0].source_count = 3;
    records[0].source_incomplete = true;
    records[1].fields[TB_SYMBOL_INDEX_SOURCE_PATH] = text("/beta/file.c");
    TbSymbolIndex_t *index = build(records, 3, &account);
    memset(first, 'x', sizeof(first) - 1);
    memset(second, 'y', sizeof(second) - 1);
    memset(sources, 0, sizeof(sources));
    memset(records, 0, sizeof(records));
    TbSymbolIndexRecord_t result;
    CHECK(tb_symbol_index_record(index, 0, &result));
    CHECK(result.identity.record_offset == 1 && result.source_count == 3 && result.source_ambiguous);
    CHECK(result.sources[1].owner.record_offset == 30 && result.sources[2].owner.record_offset == 40);
    CHECK(memcmp(result.sources[0].path.text.data, "/alpha/file.c", 13) == 0);
    filter(index, "/beta/file.c", TB_SYMBOL_MATCH_EXACT, 2, &account);
    filter(index, "/alpha", TB_SYMBOL_MATCH_PREFIX, 1, &account);
    filter(index, "file.c", TB_SYMBOL_MATCH_SUBSTRING, 2, &account);
    filter(index, "", TB_SYMBOL_MATCH_EXACT, 0, &account);
    filter(index, "", TB_SYMBOL_MATCH_PREFIX, 2, &account);
    filter(index, "/alpha/file.c/beta/file.c", TB_SYMBOL_MATCH_SUBSTRING, 0, &account);
    filter(index, NULL, TB_SYMBOL_MATCH_EXACT, 3, &account);
    tb_symbol_index_destroy(index);
    CHECK(account.used == 0);
}


static void full_path_order(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 8 * 1024 * 1024));
    char *paths[2] = {malloc(70001), malloc(70001)};
    CHECK(paths[0] && paths[1]);
    TbSymbolIndexSource_t sources[2][2] = {0};
    TbSymbolIndexRecord_t records[2] = {0};
    for (unsigned i = 0; i < 2; ++i) {
        memset(paths[i], 'a', 70000);
        paths[i][69999] = i ? 'c' : 'b';
        paths[i][70000] = 0;
        sources[i][0].path = text("/common");
        sources[i][0].owner = identity(20 + i);
        sources[i][1].path = text(paths[i]);
        sources[i][1].owner = identity(30 + i);
        records[i].identity = identity(2 - i);
        records[i].kind = TB_SYMBOL_ENTITY_FUNCTION;
        records[i].role = TB_SYMBOL_ROLE_DEFINITION;
        records[i].fields[TB_SYMBOL_INDEX_NAME] = text("same");
        records[i].sources = sources[i];
        records[i].source_count = 2;
    }
    TbSymbolIndex_t *index = build(records, 2, &account);
    TbSymbolIndexRecord_t first;
    CHECK(tb_symbol_index_record(index, 0, &first) && first.identity.record_offset == 2);
    filter(index, "b", TB_SYMBOL_MATCH_SUBSTRING, 1, &account);
    filter(index, "c", TB_SYMBOL_MATCH_SUBSTRING, 2, &account);
    tb_symbol_index_destroy(index);
    free(paths[0]);
    free(paths[1]);
    CHECK(account.used == 0);
}


static void failures(void)
{
    TbSymbolIndexSource_t source = {
        .path  = text("/source.c"),
        .owner = identity(11)
    };
    TbSymbolIndexRecord_t record = {
        .identity     = identity(1),
        .kind         = TB_SYMBOL_ENTITY_FUNCTION,
        .role         = TB_SYMBOL_ROLE_DEFINITION,
        .sources      = &source,
        .source_count = 1
    };
    TbSymbolIndexRequest_t request = {
        .capture      = capture(),
        .origin       = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .records      = &record,
        .count        = 1,
        .record_limit = 1
    };
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    measuring = &account;
    peak = 0;
    TbSymbolIndex_t *index = build(&record, 1, &account);
    size_t required = peak;
    measuring = NULL;
    tb_symbol_index_destroy(index);
    for (size_t limit = required - 1; limit <= required; ++limit) {
        CHECK(tb_symbol_budget_init(&account, limit));
        index = tb_symbol_index_create(request, &account);
        CHECK(index);
        CHECK(drive(index) == (limit == required ? TB_SYMBOL_SUCCESS : TB_SYMBOL_RESOURCE_FAILURE));
        tb_symbol_index_destroy(index);
        CHECK(account.used == 0);
    }
    CHECK(tb_symbol_budget_init(&account, 1024 * 1024));
    bool success = false;
    for (long cut = 0; cut < 30 && !success; ++cut) {
        failure = cut;
        index = tb_symbol_index_create(request, &account);
        if (index) {
            TbSymbolOutcome_e status = drive(index);
            success = status == TB_SYMBOL_SUCCESS;
            CHECK(success || status == TB_SYMBOL_RESOURCE_FAILURE);
            tb_symbol_index_destroy(index);
        }
        failure = -1;
        CHECK(account.used == 0);
    }
    CHECK(success);
    if (SIZE_MAX > UINT32_MAX) {
        TbSymbolIndexRecord_t huge = record;
        huge.source_count = (size_t)UINT32_MAX + 1;
        TbSymbolIndexRequest_t huge_request = request;
        huge_request.records = &huge;
        index = tb_symbol_index_create(huge_request, &account);
        CHECK(index && drive(index) == TB_SYMBOL_RESOURCE_FAILURE);
        tb_symbol_index_destroy(index);
        CHECK(account.used == 0);
    }
    for (unsigned malformed = 0; malformed < 7; ++malformed) {
        TbSymbolIndexSource_t bad = source;
        TbSymbolIndexRecord_t bad_record = record;
        bad_record.sources = &bad;
        if (malformed == 0)
            bad.path.available = false;
        else if (malformed == 1)
            bad.owner.kind = TB_SYMBOL_RECORD_SYMTAB;
        else if (malformed == 2)
            bad.owner.content_id = 2;
        else if (malformed == 3)
            bad.derivation = 2;
        else if (malformed == 4)
            bad.line = 1;
        else if (malformed == 5)
            bad_record.fields[TB_SYMBOL_INDEX_SOURCE_PATH] = text("/competing.c");
        else
            bad_record.sources = NULL;
        TbSymbolIndexRequest_t bad_request = request;
        bad_request.records = &bad_record;
        index = tb_symbol_index_create(bad_request, &account);
        CHECK(index && drive(index) == TB_SYMBOL_MALFORMED);
        tb_symbol_index_destroy(index);
        CHECK(account.used == 0);
    }
}


int main(void)
{
    alternatives();
    full_path_order();
    failures();
    puts("source alternatives: matching, owned bytes, physical owners, windows and failures passed");
    return 0;
}
