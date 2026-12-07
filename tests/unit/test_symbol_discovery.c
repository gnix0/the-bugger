#include "symbol/discovery.h"
#include "symbol/protocol.h"
#include "../support/check.h"

#include <string.h>

static unsigned allocation;
static unsigned fail_at;

void *__real_calloc(size_t count, size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);

void *__wrap_calloc(size_t count, size_t bytes)
{
    return ++allocation == fail_at ? NULL : __real_calloc(count, bytes);
}


static TbSymbolDiscoveryBuild_t recipe(TbSymbolDwarfSourceSelection_t *selected)
{
    return (TbSymbolDiscoveryBuild_t) {
        .handle = 1,
        .capture = {
            .context          = 2,
            .revision         = 3,
            .content          = 4,
            .content_revision = 5,
            .slot             = 6,
            .backing = {
                .bytes = 7,
                .key = {
                    .device = 8,
                    .inode  = 9
                }
            }
        },
        .root_key = {
            .device = 10,
            .inode  = 11
        },
        .root            = "/must-not-open",
        .origin          = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .provenance      = TB_SYMBOL_SEARCH_DWARF,
        .entry_limit     = 1,
        .index_bytes     = 65536,
        .temporary_bytes = 65536,
        .sources = {
            .scopes        = 1,
            .units         = 1,
            .abbreviations = 1,
            .dies          = 1,
            .attributes    = 1
        },
        .semantics = {
            .scope_nodes        = 1,
            .scope_edges        = 1,
            .relationship_nodes = 1,
            .inline_facts       = 1
        },
        .text_bytes          = 1,
        .line_entries        = 1,
        .line_fields         = 1,
        .line_rows           = 1,
        .line_files          = 1,
        .path_bytes          = 1,
        .string_section      = UINT64_MAX,
        .line_string_section = UINT64_MAX,
        .offset_section      = UINT64_MAX,
        .line_section        = UINT64_MAX,
        .selections          = selected,
        .selection_count     = 1
    };
}


static TbSymbolOutcome_e run(TbSymbolDiscoveryWork_t *work)
{
    TbSymbolWorkResult_t result;
    unsigned steps = 0;
    do {
        result = tb_symbol_discovery_work_step(work, 2048);
        CHECK(++steps < 1000);
    } while (result.outcome == TB_SYMBOL_PENDING);

    return result.outcome;
}


static void discard(TbSymbolDiscoveryWork_t *work)
{
    unsigned steps = 0;
    while (!tb_symbol_discovery_work_discard(work))
        CHECK(++steps < 1000);
}


static void malformed_builds(void)
{
    TbSymbolDwarfSourceSelection_t selected = {
        .section_index  = 1,
        .abbrev_section = 2,
        .kind           = (TbSymbolDwarfSection_e)99
    };
    TbSymbolDiscoveryBuild_t request = recipe(&selected);
    unsigned char encoded[1024];
    size_t size = tb_symbol_discovery_build_size(request);
    CHECK(size && size < sizeof(encoded));
    for (unsigned mode = 0; mode < 11; ++mode) {
        CHECK(tb_symbol_discovery_build_encode(request, encoded, size));
        size_t bytes = size;
        switch (mode) {
        case 0: break;
        case 1: encoded[0] = 0; break;
        case 2: encoded[7] = 2; break;
        case 3: bytes = 303; break;
        case 4: encoded[300] = 1; break;
        case 5: tb_symbol_protocol_put(encoded + 280, UINT32_MAX, 4); break;
        case 6: tb_symbol_protocol_put(encoded + 284, UINT32_MAX, 4); break;
        case 7: tb_symbol_protocol_put(encoded + 288, UINT32_MAX, 4); break;
        case 8: tb_symbol_protocol_put(encoded + 16, 0, 8); break;
        case 9: tb_symbol_protocol_put(encoded + 120, 0, 8); break;
        case 10: bytes = 0; break;
        }
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 65536));
        TbSymbolDiscovery_t *owner = tb_symbol_discovery_create(&account, (TbSymbolDiscoveryConfig_t) {
            .entries            = 1,
            .process_generation = 1
        });
        CHECK(owner);
        TbSymbolDiscoveryWork_t *work = tb_symbol_discovery_work_create(owner,
            TB_SYMBOL_OPERATION_DISCOVERY_BUILD, encoded, bytes);
        CHECK(work);
        CHECK(tb_symbol_discovery_work_step(work, 1).outcome == TB_SYMBOL_MALFORMED);
        CHECK(run(work) == (mode == 2 ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED));
        const unsigned char *payload = NULL;
        size_t length = 77;
        CHECK(!tb_symbol_discovery_work_result(work, &payload, &length) && !payload && length == 77);
        discard(work);
        while (!tb_symbol_discovery_discard(owner)) {}
        CHECK(!account.used);
    }
}


static void allocation_and_cancellation(void)
{
    TbSymbolDwarfSourceSelection_t selected = {
        .section_index  = 1,
        .abbrev_section = 2,
        .kind           = (TbSymbolDwarfSection_e)99
    };
    TbSymbolDiscoveryBuild_t request = recipe(&selected);
    unsigned char encoded[1024];
    size_t size = tb_symbol_discovery_build_size(request);
    CHECK(tb_symbol_discovery_build_encode(request, encoded, size));
    bool succeeded = false;
    for (unsigned point = 1; point < 16 && !succeeded; ++point) {
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 65536));
        TbSymbolDiscovery_t *owner = tb_symbol_discovery_create(&account, (TbSymbolDiscoveryConfig_t) {
            .entries            = 1,
            .process_generation = 1
        });
        CHECK(owner);
        allocation = 0;
        fail_at = point;
        TbSymbolDiscoveryWork_t *work = tb_symbol_discovery_work_create(owner,
            TB_SYMBOL_OPERATION_DISCOVERY_BUILD, encoded, size);
        if (work) {
            TbSymbolOutcome_e outcome = run(work);
            CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE || outcome == TB_SYMBOL_MALFORMED);
            succeeded = outcome == TB_SYMBOL_MALFORMED;
        }
        fail_at = 0;
        discard(work);
        while (!tb_symbol_discovery_discard(owner)) {}
        CHECK(!account.used);
    }
    CHECK(succeeded);

    for (unsigned checkpoint = 0; checkpoint < 4; ++checkpoint) {
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 65536));
        TbSymbolDiscovery_t *owner = tb_symbol_discovery_create(&account, (TbSymbolDiscoveryConfig_t) {
            .entries            = 1,
            .process_generation = 1
        });
        TbSymbolDiscoveryWork_t *work = tb_symbol_discovery_work_create(owner,
            TB_SYMBOL_OPERATION_DISCOVERY_BUILD, encoded, size);
        CHECK(owner && work);
        for (unsigned i = 0; i < checkpoint; ++i)
            (void)tb_symbol_discovery_work_step(work, 2048);
        CHECK(!tb_symbol_discovery_discard(owner));
        discard(work);
        while (!tb_symbol_discovery_discard(owner)) {}
        CHECK(!account.used);
    }
}


static void query_frames(void)
{
    const unsigned char name[] = {'a', 0, 0xff};
    TbSymbolDiscoveryWindow_t request = {
        .handle             = 1,
        .process_generation = 1,
        .query = {
            .request    = 2,
            .consumer   = 3,
            .revision   = 4,
            .generation = 5
        },
        .kinds      = 3,
        .roles      = 1,
        .provenance = 1,
        .origins    = 3,
        .name = {
            .text = {
                .data  = name,
                .bytes = sizeof(name)
            },
            .mode = TB_SYMBOL_MATCH_SUBSTRING
        }
    };
    unsigned char bytes[256];
    size_t size = tb_symbol_discovery_window_size(request);
    CHECK(size == TB_SYMBOL_DISCOVERY_WINDOW_BYTES + sizeof(name));
    for (unsigned mode = 0; mode < 8; ++mode) {
        CHECK(tb_symbol_discovery_window_encode(request, bytes, size));
        size_t length = size;
        switch (mode) {
        case 0: break;
        case 1: bytes[7] = 2; break;
        case 2: bytes[0] = 0; break;
        case 3: bytes[88] = 1; break;
        case 4: tb_symbol_protocol_put(bytes + 92, UINT32_MAX, 4); break;
        case 5: bytes[111] = 1; break;
        case 6: length = 111; break;
        case 7: tb_symbol_protocol_put(bytes + 64, 8, 4); break;
        }
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 65536));
        TbSymbolDiscovery_t *owner = tb_symbol_discovery_create(&account, (TbSymbolDiscoveryConfig_t) {
            .entries            = 1,
            .process_generation = 1
        });
        TbSymbolDiscoveryWork_t *work = tb_symbol_discovery_work_create(owner,
            TB_SYMBOL_OPERATION_DISCOVERY_QUERY, bytes, length);
        CHECK(owner && work);
        CHECK(run(work) == (mode == 0 ? TB_SYMBOL_STALE :
              mode == 1 ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED));
        discard(work);
        while (!tb_symbol_discovery_discard(owner)) {}
        CHECK(!account.used);
    }
    request.name.text.bytes = SIZE_MAX;
    CHECK(!tb_symbol_discovery_window_size(request));
}


static void combined_frames(void)
{
    TbSymbolDiscoveryWindow_t request = {
        .handle             = 1,
        .process_generation = 1,
        .query = {
            .request    = 1,
            .consumer   = 2,
            .revision   = 3,
            .generation = 4
        },
        .kinds      = 3,
        .roles      = 1,
        .provenance = 1,
        .origins    = 3
    };
    CHECK(!tb_symbol_discovery_combined_size(request, SIZE_MAX));
    for (unsigned mode = 0; mode < 8; ++mode) {
        uint64_t handles[] = {1};
        size_t count = mode ? 1 : 0;
        size_t bytes = tb_symbol_discovery_combined_size(request, count);
        unsigned char input[256];
        CHECK(bytes && tb_symbol_discovery_combined_encode(request, handles, count, input, bytes));
        switch (mode) {
        case 0: break;
        case 1: break;
        case 2: tb_symbol_protocol_put(input, UINT64_MAX, 8); break;
        case 3: tb_symbol_protocol_put(input + 8, UINT64_MAX, 8); break;
        case 4: input[16 + 7] = 2; break;
        case 5: --bytes; break;
        case 6: bytes = 15; break;
        case 7: tb_symbol_protocol_put(input + 16 + 92, UINT32_MAX, 4); break;
        }
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 65536));
        TbSymbolDiscovery_t *owner = tb_symbol_discovery_create(&account, (TbSymbolDiscoveryConfig_t) {
            .entries            = 2,
            .process_generation = 1
        });
        CHECK(owner);
        TbSymbolDiscoveryWork_t *work = tb_symbol_discovery_work_create(owner,
            TB_SYMBOL_OPERATION_DISCOVERY_MERGED, input, bytes);
        CHECK(work);
        TbSymbolOutcome_e expected = mode == 0 ? TB_SYMBOL_SUCCESS : mode == 1 ? TB_SYMBOL_STALE :
            mode == 4 ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        CHECK(run(work) == expected);
        discard(work);
        while (!tb_symbol_discovery_discard(owner)) {}
        CHECK(!account.used);
    }
}


int main(void)
{
    malformed_builds();
    allocation_and_cancellation();
    query_frames();
    combined_frames();
    puts("PASS discovery schemas, malformed profiles, cancellation and allocation ownership");

    return 0;
}
