#include "symbol/merged.h"
#include "symbol/protocol.h"
#include "../support/check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned allocation;
static unsigned fail_at;

void *__real_calloc(size_t count, size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);
void *__real_malloc(size_t bytes);
void *__wrap_malloc(size_t bytes);

void *__wrap_calloc(size_t count, size_t bytes)
{
    return ++allocation == fail_at ? NULL : __real_calloc(count, bytes);
}


void *__wrap_malloc(size_t bytes)
{
    return ++allocation == fail_at ? NULL : __real_malloc(bytes);
}


static TbSymbolIndex_t *inventory(TbSymbolBudget_t *account, unsigned parity)
{
    TbSymbolIndexRecord_t records[300] = {0};
    char                  names[300][320];
    for (unsigned i = 0; i < 300; ++i) {
        memset(names[i], 'x', 300);
        CHECK(snprintf(names[i] + 300, 20, "%06u", i * 2 + parity) == 6);
        records[i] = (TbSymbolIndexRecord_t) {
            .identity = {
                .content_id    = parity + 1,
                .kind          = TB_SYMBOL_RECORD_SYMTAB,
                .section_index = 1,
                .record_offset = i + 1
            },
            .kind   = TB_SYMBOL_ENTITY_DATA,
            .role   = TB_SYMBOL_ROLE_DEFINITION,
            .fields = {
                [TB_SYMBOL_INDEX_NAME] = {
                    .text = {
                        .data  = (const unsigned char *)names[i],
                        .bytes = 306
                    },
                    .available = true
                }
            }
        };
    }
    TbSymbolIndex_t *index =
        tb_symbol_index_create((TbSymbolIndexRequest_t) {
            .capture      = {
                .context          = parity + 1,
                .revision         = 1,
                .content          = parity + 1,
                .content_revision = 1,
                .slot             = parity + 1
            },
            .origin       = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
            .records      = records,
            .count        = 300,
            .record_limit = 300
        },
                               account);
    CHECK(index);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_index_step(index, 2048);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);

    return index;
}


static TbSymbolOutcome_e complete(TbSymbolMerged_t *merged)
{
    TbSymbolOutcome_e outcome;
    unsigned          steps = 0;
    do {
        outcome = tb_symbol_merged_step(merged);
        CHECK(++steps < 1000000);
    } while (outcome == TB_SYMBOL_PENDING);

    return outcome;
}


static void discard(TbSymbolMerged_t *merged)
{
    unsigned steps = 0;
    while (!tb_symbol_merged_discard(merged))
        CHECK(++steps < 1000);
}


int main(void)
{
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, 16 * 1024 * 1024));
    TbSymbolIndex_t       *a         = inventory(&account, 0);
    TbSymbolIndex_t       *b         = inventory(&account, 1);
    const TbSymbolIndex_t *indexes[] = {a, b};
    TbSymbolPattern_t     *name      = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {0}, &account);
    CHECK(name && tb_symbol_pattern_step(name, 256) == TB_SYMBOL_SUCCESS);
    TbSymbolSearchRequest_t search;
    tb_symbol_search_defaults(&search);
    search.name                     = name;
    search.provenance               = TB_SYMBOL_SEARCH_SYMTAB;
    TbSymbolMergedRequest_t request = {
        .indexes = indexes,
        .count   = 2,
        .search  = search,
        .query   = {
            .request    = 1,
            .consumer   = 2,
            .revision   = 3,
            .generation = 4
        }
    };
    size_t        baseline = account.used;
    unsigned char sequence[32];
    for (unsigned page = 0; page < 3; ++page) {
        request.begin            = (uint64_t)page * 256;
        TbSymbolMerged_t *merged = tb_symbol_merged_build(request, &account);
        CHECK(merged && complete(merged) == TB_SYMBOL_SUCCESS);
        TbSymbolMergedView_t view;
        CHECK(tb_symbol_merged_view(merged, &view));
        CHECK(view.total == 600 && view.begin == request.begin);
        if (!page)
            memcpy(sequence, view.sequence, sizeof(sequence));
        else
            CHECK(memcmp(sequence, view.sequence, sizeof(sequence)) == 0);
        TbSymbolMatchText_t payload;
        CHECK(tb_symbol_merged_payload(merged, &payload) && payload.bytes < TB_SYMBOL_WINDOW_BYTES);
        TbSymbolMerged_t *decoded = tb_symbol_merged_decode(payload.data, payload.bytes, &account);
        CHECK(decoded && complete(decoded) == TB_SYMBOL_SUCCESS);
        for (size_t i = 0; i < view.end - view.begin; ++i) {
            size_t               member;
            TbSymbolWindowView_t scope;
            TbSymbolWindowRow_t  row;
            CHECK(tb_symbol_merged_row(decoded, i, &member, &scope, &row));
            uint64_t ordinal = view.begin + i;
            CHECK(member == ordinal % 2 && row.identity.record_offset == ordinal / 2 + 1);
            CHECK(row.fields[0].truncated && row.fields[0].original_bytes == 306);
            CHECK(scope.cursor.capture.context == member + 1);
        }
        discard(decoded);
        if (!page) {
            unsigned char *copy = malloc(payload.bytes);
            CHECK(copy);
            memcpy(copy, payload.data, payload.bytes);
            for (unsigned mode = 0; mode < 4; ++mode) {
                memcpy(copy, payload.data, payload.bytes);
                size_t bytes = payload.bytes;
                if (!mode)
                    copy[0] = 0;
                if (mode == 1)
                    copy[7] = 2;
                if (mode == 2)
                    copy[64] = 1;
                if (mode == 3)
                    --bytes;
                decoded = tb_symbol_merged_decode(copy, bytes, &account);
                CHECK(decoded &&
                      complete(decoded) == (mode == 1 ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED));
                CHECK(!tb_symbol_merged_view(decoded, &view));
                discard(decoded);
            }
            free(copy);
        }
        discard(merged);
        CHECK(account.used == baseline);
    }
    request.begin = 0;
    for (unsigned position = 1; position < 20; ++position) {
        TbSymbolMerged_t *merged = tb_symbol_merged_build(request, &account);
        CHECK(merged);
        for (unsigned i = 0; i < position * 100; ++i)
            (void)tb_symbol_merged_step(merged);
        discard(merged);
        CHECK(account.used == baseline);
    }
    bool success = false;
    for (unsigned failure = 1; failure < 24; ++failure) {
        allocation               = 0;
        fail_at                  = failure < 20 ? failure : 128U << (failure - 20);
        TbSymbolMerged_t *merged = tb_symbol_merged_build(request, &account);
        if (merged) {
            TbSymbolOutcome_e outcome = complete(merged);
            CHECK(outcome == TB_SYMBOL_SUCCESS || outcome == TB_SYMBOL_RESOURCE_FAILURE);
            success = outcome == TB_SYMBOL_SUCCESS;
            discard(merged);
        }
        fail_at = 0;
        CHECK(account.used == baseline);
        if (success)
            break;
    }
    CHECK(success);
    request.count           = 0;
    TbSymbolMerged_t *empty = tb_symbol_merged_build(request, &account);
    CHECK(empty && complete(empty) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t view;
    CHECK(tb_symbol_merged_view(empty, &view) && !view.total && !view.end);
    discard(empty);
    tb_symbol_pattern_destroy(name);
    tb_symbol_index_destroy(a);
    tb_symbol_index_destroy(b);
    CHECK(!account.used);
    puts("PASS combined full-name ordering, 600 reachable records, stable windows, decode and cleanup");

    return 0;
}
