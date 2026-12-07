#define _POSIX_C_SOURCE 200809L
#include "symbol/results.h"
#include "symbol/protocol.h"
#include "symbol/worker.h"
#include "../support/check.h"

#include <fcntl.h>
#include <gelf.h>
#include <libelf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <signal.h>
#include <unistd.h>

typedef struct {
    char                           root[64];
    TbSymbolStorage_t             *storage;
    TbSymbolStorageKey_t           root_key;
    TbSymbolArtifactCapture_t      capture;
    TbSymbolDiscoveryBuild_t       build;
    TbSymbolDwarfSourceSelection_t selections[16];
    TbSymbolDwarfInfoAssociation_t associations[16];
    unsigned char                 *encoded;
    size_t                         bytes;
} File_t;

typedef struct {
    TbSymbolWorkIdentity_t identity;
    TbSymbolOutcome_e     outcome;
    bool                  complete;
    bool                  released;
} Interest_t;

typedef struct {
    TbSymbolBudget_t       frontend;
    TbSymbolBudget_t       construction;
    TbSymbolBudget_t       evidence;
    TbSymbolBudget_t       storage_account;
    TbSymbolArtifactIds_t  artifact_ids;
    TbSymbolCompanionIds_t companion_ids;
    TbSymbolEvidenceIds_t  evidence_ids;
    TbSymbolResultIds_t    result_ids;
    TbSymbolArtifacts_t   *artifacts;
    TbSymbolCompanions_t  *companions;
    TbSymbolEvidence_t    *facts;
    TbSymbolQueryScopes_t *scopes;
    TbSymbolHelper_t      *helper;
    TbSymbolResults_t     *results;
    TbSymbolResults_t     *panes[32];
    Interest_t             interests[128];
    size_t                 interest_count;
    unsigned               replies;
    unsigned               releases;
    File_t                 files[2];
    unsigned               builds;
    unsigned               drops;
    unsigned               fail_build;
    bool                   corrupt_receipt;
    bool                   malformed_build;
    uint32_t               malformed_detail;
    bool                   malformed_worker;
    bool                   wrong_sequence;
    bool                   reject_reply;
    bool                   reject_decode;
    bool                   decode_ready;
    uint64_t               decode_request;
    unsigned char         *injected;
    TbSymbolQueryScope_t  *captured;
} Fixture_t;

static void recipe(File_t *fixture, const char *path)
{
    CHECK(elf_version(EV_CURRENT) != EV_NONE);
    int descriptor = open(path, O_RDONLY | O_CLOEXEC);
    CHECK(descriptor >= 0);
    Elf *elf = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(elf);
    size_t names;
    CHECK(elf_getshdrstrndx(elf, &names) == 0);
    size_t   count        = 0;
    uint64_t abbreviation = UINT64_MAX;
    uint64_t strings      = UINT64_MAX;
    uint64_t line_strings = UINT64_MAX;
    uint64_t offsets      = UINT64_MAX;
    uint64_t lines        = UINT64_MAX;
    Elf_Scn *section      = NULL;
    while ((section = elf_nextscn(elf, section))) {
        GElf_Shdr header;
        CHECK(gelf_getshdr(section, &header));
        const char *name = elf_strptr(elf, names, header.sh_name);
        CHECK(name);
        if (strcmp(name, ".debug_abbrev") == 0)
            abbreviation = elf_ndxscn(section);
        if (strcmp(name, ".debug_str") == 0)
            strings = elf_ndxscn(section);
        if (strcmp(name, ".debug_line_str") == 0)
            line_strings = elf_ndxscn(section);
        if (strcmp(name, ".debug_str_offsets") == 0)
            offsets = elf_ndxscn(section);
        if (strcmp(name, ".debug_line") == 0)
            lines = elf_ndxscn(section);
        if (strcmp(name, ".debug_info") == 0 || strcmp(name, ".debug_types") == 0) {
            CHECK(count < 16);
            fixture->selections[count++] = (TbSymbolDwarfSourceSelection_t) {
                .section_index = elf_ndxscn(section),
                .kind          = strcmp(name, ".debug_info") == 0 ?
                    TB_SYMBOL_DWARF_INFO : TB_SYMBOL_DWARF_TYPES
            };
        }
    }
    CHECK(elf_end(elf) == 0 && close(descriptor) == 0);
    size_t info = SIZE_MAX;
    for (size_t i = 0; i < count; ++i) {
        fixture->selections[i].abbrev_section = abbreviation;
        if (fixture->selections[i].kind == TB_SYMBOL_DWARF_INFO)
            info = i;
    }
    CHECK(info != SIZE_MAX);
    for (size_t i = 0; i < count; ++i) {
        fixture->associations[i] = (TbSymbolDwarfInfoAssociation_t) {
            .source_scope = i,
            .info_scope   = info
        };
    }

    fixture->build = (TbSymbolDiscoveryBuild_t) {
        .handle      = 1,
        .capture     = fixture->capture,
        .root_key    = fixture->root_key,
        .root        = fixture->root,
        .origin      = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .provenance  = TB_SYMBOL_SEARCH_DWARF,
        .origin_path = {
            .data  = (const unsigned char *)path,
            .bytes = strlen(path)
        },
        .entry_limit     = 100000,
        .index_bytes     = 16 * 1024 * 1024,
        .temporary_bytes = 16 * 1024 * 1024,
        .sources         = {
            .scopes        = 16,
            .units         = 128,
            .abbreviations = 128,
            .dies          = 100000,
            .attributes    = 500000
        },
        .semantics = {
            .scope_nodes        = 64,
            .scope_edges        = 256,
            .relationship_nodes = 64,
            .inline_facts       = 64
        },
        .text_bytes          = 1024 * 1024,
        .line_entries        = 4096,
        .line_fields         = 16384,
        .line_rows           = 16384,
        .line_files          = 1024,
        .path_bytes          = 8192,
        .string_section      = strings,
        .line_string_section = line_strings,
        .offset_section      = offsets,
        .line_section        = lines,
        .selections          = fixture->selections,
        .selection_count     = count,
        .associations        = fixture->associations,
        .association_count   = count
    };
}


static bool receive(void *context, const TbSymbolWorkIdentity_t *identity, TbSymbolHelperResult_t result)
{
    Fixture_t    *fixture = context;
    if (identity->consumer >= 1000) {
        for (size_t i = 0; i < fixture->interest_count; ++i) {
            Interest_t *interest = &fixture->interests[i];
            if (interest->identity.request != identity->request)
                continue;
            CHECK(!interest->complete && result.descriptor == -1);
            interest->outcome  = result.outcome;
            interest->complete = true;
            if (result.outcome == TB_SYMBOL_SUCCESS && result.length) {
                TbSymbolDiscoveryReceipt_t decoded;
                CHECK(tb_symbol_discovery_receipt_decode(result.payload, result.length, &decoded));
                CHECK(decoded.capture.context == fixture->files[0].capture.context);
            }
            ++fixture->replies;
            return true;
        }
        CHECK(false);
    }
    CHECK(identity->consumer >= 17 && identity->consumer < 49);
    TbSymbolResults_t *owner = fixture->panes[identity->consumer - 17];
    if (!owner)
        owner = fixture->results;
    unsigned char receipt[TB_SYMBOL_DISCOVERY_RECEIPT_BYTES];
    if (result.outcome == TB_SYMBOL_SUCCESS && !result.length)
        ++fixture->drops;
    if (result.outcome == TB_SYMBOL_SUCCESS && result.length == sizeof(receipt)) {
        CHECK(result.worker_completed);
        ++fixture->builds;
        if (fixture->builds == fixture->fail_build) {
            result.outcome = TB_SYMBOL_RESOURCE_FAILURE;
            result.length  = 0;
        } else if (fixture->malformed_build) {
            result.outcome          = TB_SYMBOL_MALFORMED;
            result.length           = 0;
            result.detail           = fixture->malformed_detail;
            result.worker_completed = fixture->malformed_worker;
        } else if (fixture->corrupt_receipt) {
            memcpy(receipt, result.payload, sizeof(receipt));
            receipt[399]   = 1;
            result.payload = receipt;
        }
    }

    if (fixture->wrong_sequence && result.outcome == TB_SYMBOL_SUCCESS && result.length >= 104 &&
        memcmp(result.payload, "TBMW", 4) == 0) {
        if (!fixture->injected) {
            fixture->injected = malloc(result.length);
            CHECK(fixture->injected);
            memcpy(fixture->injected, result.payload, result.length);
            fixture->injected[72] ^= 1U;
        }
        result.payload = fixture->injected;
    }
    bool merged = result.outcome == TB_SYMBOL_SUCCESS && result.length >= 104 &&
        memcmp(result.payload, "TBMW", 4) == 0;
    size_t allowance = fixture->construction.limit;

    if (merged && fixture->reject_reply)
        fixture->construction.limit = fixture->construction.used;
    bool accepted = tb_symbol_results_receive(owner, identity, result);
    fixture->construction.limit = allowance;
    if (merged && accepted && fixture->reject_decode)
        fixture->decode_request = identity->request;
    if (accepted) {
        free(fixture->injected);
        fixture->injected = NULL;
    }

    return accepted;
}


static bool released(void *context, const TbSymbolWorkIdentity_t *identity, uint64_t generation)
{
    Fixture_t *fixture = context;

    if (identity->consumer >= 1000) {
        for (size_t i = 0; i < fixture->interest_count; ++i) {
            Interest_t *interest = &fixture->interests[i];
            if (interest->identity.request != identity->request)
                continue;
            CHECK(interest->complete && !interest->released);
            CHECK(generation == tb_symbol_helper_process_generation(fixture->helper));
            interest->released = true;
            ++fixture->releases;
            return true;
        }
        CHECK(false);
    }
    CHECK(identity->consumer >= 17 && identity->consumer < 49);
    TbSymbolResults_t *owner = fixture->panes[identity->consumer - 17];
    if (!owner)
        owner = fixture->results;

    bool accepted = tb_symbol_results_released(owner, identity, generation);
    if (accepted && identity->request == fixture->decode_request)
        fixture->decode_ready = true;

    return accepted;
}


static void pump(Fixture_t *fixture)
{
    tb_symbol_helper_pump_with_release(fixture->helper, receive, released, fixture);
    struct pollfd descriptors[2];
    size_t        count = tb_symbol_helper_pollfds(fixture->helper, descriptors);
    CHECK(poll(descriptors, (nfds_t)count, tb_symbol_helper_timeout(fixture->helper, 1)) >= 0);
}


static TbSymbolOutcome_e finish(Fixture_t *fixture)
{
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned step = 0; step < 200000 && outcome == TB_SYMBOL_PENDING; ++step) {
        pump(fixture);
        outcome = tb_symbol_results_step(fixture->results);
    }
    CHECK(outcome != TB_SYMBOL_PENDING);

    return outcome;
}


static void worker(Fixture_t *fixture, const char *executable, bool start)
{
    if (start)
        CHECK(tb_symbol_helper_start(fixture->helper, executable));
    else
        tb_symbol_helper_close(fixture->helper);
    TbSymbolHelperState_e expected = start ? TB_SYMBOL_HELPER_READY : TB_SYMBOL_HELPER_IDLE;
    for (unsigned i = 0; i < 10000 && tb_symbol_helper_state(fixture->helper) != expected; ++i)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->helper) == expected);
}


static void admit(Fixture_t *fixture, File_t *file, const char *path)
{
    CHECK(snprintf(file->root, sizeof(file->root), "/tmp/tb-results-XXXXXX") > 0);
    CHECK(mkdtemp(file->root) && rmdir(file->root) == 0);
    file->storage = tb_symbol_storage_create(file->root, NULL, &fixture->storage_account);
    CHECK(file->storage);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_storage_step(file->storage);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_storage_key(file->storage, &file->root_key));
    uint64_t context = tb_symbol_artifact_prepare(fixture->artifacts, path);
    CHECK(context);
    int writer = tb_symbol_storage_writer(file->storage, context);
    int input  = open(path, O_RDONLY | O_CLOEXEC);
    CHECK(writer >= 0 && input >= 0);
    unsigned char bytes[4096];
    TbSha256_t    hash;
    CHECK(tb_sha256_init(&hash));
    ssize_t count;
    while ((count = read(input, bytes, sizeof(bytes))) > 0) {
        CHECK(write(writer, bytes, (size_t)count) == count);
        CHECK(tb_sha256_update(&hash, bytes, (size_t)count));
    }
    CHECK(count == 0 && close(input) == 0 && fchmod(writer, 0400) == 0 && close(writer) == 0);
    TbSymbolStorageInfo_t backing;
    CHECK(tb_symbol_storage_info(file->storage, context, &backing));
    CHECK(tb_symbol_artifact_offer(fixture->artifacts, context,
                                   (TbSymbolAcquireOffer_t) {
                                       .bytes = backing.bytes,
                                       .key   = backing.key
                                   }) ==
          TB_SYMBOL_SUCCESS);
    TbSymbolAcquiredBytes_t retained = {
        .bytes      = backing.bytes,
        .descriptor = tb_symbol_storage_reader(file->storage, context, &backing),
        .key        = backing.key
    };
    CHECK(retained.descriptor >= 0 && tb_sha256_final(&hash, hash.length, retained.digest));
    CHECK(tb_symbol_artifact_accept(fixture->artifacts, context, &retained) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_artifact_publish(fixture->artifacts, context));
    TbSymbolArtifactLease_t *lease = tb_symbol_artifact_lease(fixture->artifacts, context);
    CHECK(lease && tb_symbol_artifact_lease_capture(lease, &file->capture));
    tb_symbol_artifact_lease_release(lease);
    CHECK(tb_symbol_query_scope_register(fixture->scopes, context) == TB_SYMBOL_SUCCESS);
    recipe(file, path);
    file->bytes   = tb_symbol_discovery_build_size(file->build);
    file->encoded = malloc(file->bytes);
    CHECK(file->encoded && tb_symbol_discovery_build_encode(file->build, file->encoded, file->bytes));
}


static TbSymbolResults_t *results_for(Fixture_t *fixture, uint64_t consumer)
{
    return tb_symbol_results_create(
        (TbSymbolResultsConfig_t) {
            .helper       = fixture->helper,
            .artifacts    = fixture->artifacts,
            .evidence     = fixture->facts,
            .frontend     = &fixture->frontend,
            .construction = &fixture->construction,
            .identities   = &fixture->result_ids,
            .limits       = {
                .members      = 8,
                .recipe_bytes = 1024 * 1024
            },
            .consumer     = consumer
        });
}


static void setup(Fixture_t *fixture, const char *executable)
{
    CHECK(tb_symbol_budget_init(&fixture->frontend, 128 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&fixture->construction, 16 * 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&fixture->evidence, 16 * 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init(&fixture->storage_account, 1024 * 1024));
    fixture->artifacts  = tb_symbol_artifacts_create(256 * 1024 * 1024, 1024 * 1024 * 1024,
                                                     &fixture->artifact_ids, &fixture->frontend);
    fixture->companions = tb_symbol_companions_create(
        fixture->artifacts, &fixture->companion_ids,
        (TbSymbolCompanionBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence,
            .construction = &fixture->construction
        },
        (TbSymbolCompanionLimits_t) {
            .facts       = 16,
            .inspections = 8,
            .attachments = 8,
            .scopes      = 128
        });
    fixture->facts = tb_symbol_evidence_create(
        fixture->artifacts, &fixture->evidence_ids,
        (TbSymbolEvidenceBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence,
            .construction = &fixture->construction
        },
        (TbSymbolEvidenceLimits_t) {
            .facts        = 512,
            .builds       = 64,
            .claims       = 16,
            .dependencies = 128
        });
    fixture->scopes =
        tb_symbol_query_scopes_create(fixture->artifacts, fixture->companions, &fixture->frontend,
                                      (TbSymbolQueryScopeLimits_t) {
                                          .primaries = 8,
                                          .captures  = 128
                                      });
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    config.decoder_bytes     = 64 * 1024 * 1024;
    config.discovery_entries = 96;
    fixture->helper          = tb_symbol_helper_create(&config, &fixture->frontend);
    fixture->results = results_for(fixture, 17);
    CHECK(fixture->artifacts && fixture->companions && fixture->facts && fixture->scopes && fixture->helper &&
          fixture->results);
    worker(fixture, executable, true);
}


static void commit(Fixture_t *fixture, TbSymbolMatchText_t recipes[2], const char *name)
{
    TbSymbolWorkIdentity_t identity = {
        .request    = ++fixture->result_ids.request,
        .consumer   = 17,
        .revision   = fixture->result_ids.request,
        .generation = 1
    };
    TbSymbolQueryScope_t  *scope;
    CHECK(tb_symbol_query_scope_begin(fixture->scopes, (TbSymbolQueryScopeRequest_t) {
        .identity = identity
    },
                                      &scope) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_query_scope_step(scope);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    size_t count;
    CHECK(tb_symbol_query_scope_count(scope, &count) && count <= 2);
    for (size_t i = 0; i < count; ++i) {
        TbSymbolCompanionScopeMember_t member;
        CHECK(tb_symbol_query_scope_member(scope, i, &member));
        unsigned file = member.capture.context == fixture->files[0].capture.context ? 0 : 1;
        CHECK(member.capture.context == fixture->files[file].capture.context);
        recipes[i] = (TbSymbolMatchText_t) {
            .data  = fixture->files[file].encoded,
            .bytes = fixture->files[file].bytes
        };
    }
    CHECK(tb_symbol_results_commit(
              fixture->results, scope, recipes,
              (TbSymbolDiscoveryWindow_t) {
                  .query      = identity,
                  .kinds      = TB_SYMBOL_SEARCH_FUNCTION | TB_SYMBOL_SEARCH_DATA,
                  .roles      = TB_SYMBOL_SEARCH_DEFINITION,
                  .provenance = TB_SYMBOL_SEARCH_DWARF,
                  .origins    = TB_SYMBOL_SEARCH_PRIMARY | TB_SYMBOL_SEARCH_COMPANION,
                  .name       = {
                      .text = {
                          .data  = (const unsigned char *)name,
                          .bytes = strlen(name)
                      },
                      .mode = TB_SYMBOL_MATCH_EXACT
                  }
              }) == TB_SYMBOL_SUCCESS);
    fixture->captured = scope;
}


static TbSymbolMergedView_t view(Fixture_t *fixture, bool historical)
{
    TbSymbolMergedView_t result;
    bool                 actual;
    CHECK(tb_symbol_results_view(fixture->results, &result, &actual) && actual == historical);

    return result;
}


static TbSymbolWorkIdentity_t raw_identity(Fixture_t *fixture)
{
    CHECK(fixture->interest_count < 128);
    TbSymbolWorkIdentity_t identity = {
        .request    = ++fixture->result_ids.request,
        .consumer   = 1000 + fixture->interest_count,
        .revision   = 1,
        .generation = 1
    };
    fixture->interests[fixture->interest_count++].identity = identity;

    return identity;
}


static void wait_interests(Fixture_t *fixture, unsigned replies, unsigned releases)
{
    for (unsigned i = 0; i < 200000 &&
         (fixture->replies != replies || fixture->releases != releases); ++i) {
        pump(fixture);
        for (unsigned pane = 0; pane < 32; ++pane) {
            if (fixture->panes[pane])
                (void)tb_symbol_results_step(fixture->panes[pane]);
        }
    }
    CHECK(fixture->replies == replies && fixture->releases == releases);
}


static void saturated_and_shared(Fixture_t *fixture)
{
    unsigned char drop[24] = {0x54, 0x42, 0x44, 0x44, 0, 0, 0, 1};
    tb_symbol_protocol_put(drop + 8, tb_symbol_helper_process_generation(fixture->helper), 8);
    tb_symbol_protocol_put(drop + 16, UINT64_MAX, 8);
    for (unsigned i = 0; i < 64; ++i) {
        TbSymbolHelperRequest_t request = {
            .identity  = raw_identity(fixture),
            .operation = TB_SYMBOL_OPERATION_DISCOVERY_DROP,
            .priority  = TB_SYMBOL_INTERACTIVE,
            .arguments = drop,
            .length    = sizeof(drop)
        };
        CHECK(tb_symbol_helper_submit(fixture->helper, &request) == TB_SYMBOL_ADMITTED);
    }
    TbSymbolHelperRequest_t rejected = {
        .identity  = {
            .request    = fixture->result_ids.request + 1,
            .consumer   = 2000,
            .revision   = 1,
            .generation = 1
        },
        .operation = TB_SYMBOL_OPERATION_DISCOVERY_DROP,
        .priority  = TB_SYMBOL_INTERACTIVE,
        .arguments = drop,
        .length    = sizeof(drop)
    };
    CHECK(tb_symbol_helper_jobs(fixture->helper) == 64);
    CHECK(tb_symbol_helper_submit(fixture->helper, &rejected) == TB_SYMBOL_BUSY);
    for (unsigned i = 0; i < 64; ++i)
        CHECK(tb_symbol_helper_cancel(fixture->helper, fixture->interests[i].identity));
    wait_interests(fixture, 64, 64);
    for (unsigned i = 0; i < 64; ++i)
        CHECK(fixture->interests[i].outcome == TB_SYMBOL_CANCELLED);

    for (unsigned i = 0; i < 32; ++i)
        CHECK(tb_symbol_results_navigate(fixture->panes[i], 0, false) == TB_SYMBOL_SUCCESS);
    memset(fixture->interests, 0, sizeof(fixture->interests));
    fixture->interest_count = 0;
    fixture->replies        = 0;
    fixture->releases       = 0;

    File_t        *file   = &fixture->files[0];
    unsigned char *recipe = malloc(file->bytes);
    CHECK(recipe);
    memcpy(recipe, file->encoded, file->bytes);
    uint64_t handle = ++fixture->result_ids.handle;
    tb_symbol_protocol_put(recipe + 8, handle, 8);
    TbSymbolWorkIdentity_t root = raw_identity(fixture);
    CHECK(tb_symbol_helper_submit(fixture->helper, &(TbSymbolHelperRequest_t) {
        .identity  = root,
        .operation = TB_SYMBOL_OPERATION_DISCOVERY_BUILD,
        .priority  = TB_SYMBOL_CONSTRUCTION,
        .heavy     = true,
        .arguments = recipe,
        .length    = file->bytes
    }) == TB_SYMBOL_ADMITTED);
    free(recipe);
    for (unsigned i = 1; i < 64; ++i)
        CHECK(tb_symbol_helper_attach(fixture->helper, root.request, raw_identity(fixture)));
    for (unsigned i = 0; i < 64; i += 2)
        CHECK(tb_symbol_helper_cancel(fixture->helper, fixture->interests[i].identity));
    CHECK(tb_symbol_helper_jobs(fixture->helper) == 1);
    wait_interests(fixture, 64, 1);
    for (unsigned i = 0; i < 64; ++i) {
        CHECK(fixture->interests[i].outcome == (i % 2 ? TB_SYMBOL_SUCCESS : TB_SYMBOL_CANCELLED));
        CHECK(fixture->interests[i].released == (i == 0));
    }
    tb_symbol_protocol_put(drop + 16, handle, 8);
    CHECK(tb_symbol_helper_submit(fixture->helper, &(TbSymbolHelperRequest_t) {
        .identity  = raw_identity(fixture),
        .operation = TB_SYMBOL_OPERATION_DISCOVERY_DROP,
        .priority  = TB_SYMBOL_INTERACTIVE,
        .arguments = drop,
        .length    = sizeof(drop)
    }) == TB_SYMBOL_ADMITTED);
    wait_interests(fixture, 65, 2);
    CHECK(fixture->interests[64].outcome == TB_SYMBOL_SUCCESS);
}


static uint64_t pane_commit(Fixture_t *fixture, unsigned pane, TbSymbolMatchText_t *recipe,
                             const char *name, TbSymbolOutcome_e expected)
{
    unsigned file = pane % 2;
    *recipe = (TbSymbolMatchText_t) {
        .data  = fixture->files[file].encoded,
        .bytes = fixture->files[file].bytes
    };
    TbSymbolWorkIdentity_t identity = {
        .request    = ++fixture->result_ids.request,
        .consumer   = 17 + pane,
        .revision   = fixture->result_ids.request,
        .generation = 1
    };
    TbSymbolQueryScope_t *scope;
    CHECK(tb_symbol_query_scope_begin(fixture->scopes, (TbSymbolQueryScopeRequest_t) {
        .identity = identity,
        .selected = fixture->files[file].capture.context
    }, &scope) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_query_scope_step(scope);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    outcome = tb_symbol_results_commit(fixture->panes[pane], scope, recipe, (TbSymbolDiscoveryWindow_t) {
        .query      = identity,
        .kinds      = TB_SYMBOL_SEARCH_FUNCTION | TB_SYMBOL_SEARCH_DATA,
        .roles      = TB_SYMBOL_SEARCH_DEFINITION,
        .provenance = TB_SYMBOL_SEARCH_DWARF,
        .origins    = TB_SYMBOL_SEARCH_PRIMARY,
        .name       = {
            .text = {
                .data  = (const unsigned char *)name,
                .bytes = strlen(name)
            },
            .mode = TB_SYMBOL_MATCH_EXACT
        }
    });
    CHECK(outcome == expected);
    if (outcome != TB_SYMBOL_SUCCESS) {
        while (!tb_symbol_query_scope_discard(scope)) {
        }
    }

    return identity.request;
}


static void settle_panes(Fixture_t *fixture, const TbSymbolOutcome_e expected[32], const char *phase)
{
    TbSymbolOutcome_e outcomes[32] = {0};
    for (unsigned turn = 0; turn < 5000000; ++turn) {
        bool pending = false;
        pump(fixture);
        for (unsigned i = 0; i < 32; ++i) {
            outcomes[i] = tb_symbol_results_step(fixture->panes[i]);
            pending |= outcomes[i] == TB_SYMBOL_PENDING;
        }
        if (!pending) {
            for (unsigned i = 0; i < 32; ++i) {
                if (outcomes[i] != expected[i]) {
                    fprintf(stderr, "%s pane %u: expected %u, got %u; helper state %u, jobs %zu: %s\n",
                            phase, i, expected[i], outcomes[i], tb_symbol_helper_state(fixture->helper),
                            tb_symbol_helper_jobs(fixture->helper), tb_symbol_helper_error(fixture->helper));
                }
                CHECK(outcomes[i] == expected[i]);
            }
            return;
        }
    }
    CHECK(false);
}


static TbSymbolMergedView_t pane_view(Fixture_t *fixture, unsigned pane)
{
    TbSymbolMergedView_t result;
    bool historical;
    CHECK(tb_symbol_results_view(fixture->panes[pane], &result, &historical) && !historical);

    return result;
}


static void concurrent(Fixture_t *fixture)
{
    TbSymbolMatchText_t recipes[32][3];
    TbSymbolOutcome_e expected[32];
    uint64_t prior[32];
    uint64_t replacement[32];
    fixture->panes[0] = fixture->results;
    for (unsigned i = 1; i < 32; ++i) {
        fixture->panes[i] = results_for(fixture, 17 + i);
        CHECK(fixture->panes[i]);
    }
    for (unsigned i = 0; i < 32; ++i) {
        expected[i] = TB_SYMBOL_SUCCESS;
        (void)pane_commit(fixture, i, &recipes[i][0], "duplicate_counter", TB_SYMBOL_SUCCESS);
    }
    settle_panes(fixture, expected, "initial publication");
    for (unsigned i = 0; i < 32; ++i) {
        TbSymbolMergedView_t current = pane_view(fixture, i);
        CHECK(current.total == 2);
        prior[i] = current.query.request;
    }

    /* All owners keep their previous result while two successive replacements
     * retire independently. A third cannot consume an unbounded retirement slot. */
    for (unsigned i = 0; i < 32; ++i) {
        (void)pane_commit(fixture, i, &recipes[i][0], "missing", TB_SYMBOL_SUCCESS);
        replacement[i] = pane_commit(fixture, i, &recipes[i][1], "duplicate_counter", TB_SYMBOL_SUCCESS);
        (void)pane_commit(fixture, i, &recipes[i][2], "missing", TB_SYMBOL_RESOURCE_FAILURE);
        CHECK(pane_view(fixture, i).query.request == prior[i]);
        if (i % 2 == 0) {
            tb_symbol_results_cancel(fixture->panes[i]);
            expected[i] = TB_SYMBOL_CANCELLED;
        }
    }
    settle_panes(fixture, expected, "replacement/cancellation");
    for (unsigned i = 0; i < 32; ++i) {
        TbSymbolMergedView_t current = pane_view(fixture, i);
        CHECK(current.total == 2 && current.query.request == (i % 2 ? replacement[i] : prior[i]));
        expected[i] = TB_SYMBOL_SUCCESS;
    }

    /* A new shared construction runs beside all panes' navigation. Cancelling
     * its root and half the interests must neither stop survivors nor these panes. */
    saturated_and_shared(fixture);
    settle_panes(fixture, expected, "shared construction/navigation");
    for (unsigned i = 0; i < 32; ++i)
        CHECK(pane_view(fixture, i).total == 2);

    /* Membership changes invalidate only captures containing that primary;
     * independently retained byte/metadata ownership is reclaimed separately. */
    uint64_t revision = tb_symbol_artifact_revise(fixture->artifacts, fixture->files[0].capture.context,
                                                 fixture->files[0].capture.revision);
    CHECK(revision);
    for (unsigned i = 0; i < 32; ++i) {
        TbSymbolMergedView_t current;
        bool historical;
        CHECK(tb_symbol_results_view(fixture->panes[i], &current, &historical) == (i % 2 != 0));
        CHECK(tb_symbol_results_navigate(fixture->panes[i], 0, false) ==
              (i % 2 ? TB_SYMBOL_SUCCESS : TB_SYMBOL_STALE));
        expected[i] = TB_SYMBOL_SUCCESS;
    }
    fixture->files[0].capture.revision = revision;
    fixture->files[0].build.capture   = fixture->files[0].capture;
    CHECK(tb_symbol_discovery_build_encode(fixture->files[0].build, fixture->files[0].encoded,
                                           fixture->files[0].bytes));
    for (unsigned i = 0; i < 32; i += 2)
        (void)pane_commit(fixture, i, &recipes[i][0], "duplicate_counter", TB_SYMBOL_SUCCESS);
    settle_panes(fixture, expected, "revised scope");

    /* Historical display owns no recipe/backing leases after bounded cleanup;
     * destroying the other consumers cannot retire a sibling's indexes. */
    for (unsigned i = 1; i < 32; ++i)
        CHECK(tb_symbol_results_close(fixture->panes[i]));
    for (unsigned turn = 0; turn < 5000000; ++turn) {
        bool pending = false;
        pump(fixture);
        for (unsigned i = 1; i < 32; ++i) {
            if (!fixture->panes[i])
                continue;
            (void)tb_symbol_results_step(fixture->panes[i]);
            if (tb_symbol_results_destroy(fixture->panes[i]))
                fixture->panes[i] = NULL;
            else
                pending = true;
        }
        if (!pending)
            break;
    }
    for (unsigned i = 1; i < 32; ++i)
        CHECK(!fixture->panes[i]);
    CHECK(pane_view(fixture, 0).total == 2);
    fixture->panes[0] = NULL;
    puts("PASS 32 independent consumers, replacement/cancellation isolation, 64-job Busy, "
         "64 shared interests and scoped invalidation");
}


static void pressure(Fixture_t *fixture, TbSymbolMatchText_t recipes[2])
{
    uint64_t original       = view(fixture, false).query.request;
    size_t   evidence_limit = fixture->evidence.limit;

    fixture->evidence.limit = fixture->evidence.used;
    commit(fixture, recipes, "missing");
    CHECK(finish(fixture) == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(view(fixture, false).query.request == original);
    fixture->evidence.limit = evidence_limit;

    fixture->reject_reply = true;
    CHECK(tb_symbol_results_navigate(fixture->results, 0, false) == TB_SYMBOL_SUCCESS);
    CHECK(finish(fixture) == TB_SYMBOL_RESOURCE_FAILURE);
    fixture->reject_reply = false;
    CHECK(view(fixture, false).query.request == original);

    fixture->reject_decode = true;
    CHECK(tb_symbol_results_navigate(fixture->results, 0, false) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 200000 && outcome == TB_SYMBOL_PENDING; ++i) {
        pump(fixture);
        size_t allowance = fixture->frontend.limit;
        if (fixture->decode_ready)
            fixture->frontend.limit = fixture->frontend.used;
        outcome = tb_symbol_results_step(fixture->results);
        fixture->frontend.limit = allowance;
        if (fixture->decode_ready) {
            fixture->decode_ready   = false;
            fixture->decode_request = 0;
            fixture->reject_decode  = false;
        }
    }
    CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(view(fixture, false).query.request == original);
    CHECK(!fixture->reject_decode);

    fixture->malformed_build = true;
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_SUCCESS);
    CHECK(finish(fixture) == TB_SYMBOL_MALFORMED);
    CHECK(view(fixture, false).query.request == original);
    fixture->malformed_detail = TB_SYMBOL_DETAIL_DISCOVERY;
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_SUCCESS);
    CHECK(finish(fixture) == TB_SYMBOL_MALFORMED);
    CHECK(view(fixture, false).query.request == original);
    fixture->malformed_worker = true;
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_SUCCESS);
    CHECK(finish(fixture) == TB_SYMBOL_MALFORMED);
    TbSymbolMergedView_t invalid;
    bool was_historical;
    CHECK(!tb_symbol_results_view(fixture->results, &invalid, &was_historical));
    CHECK(!tb_symbol_results_close(fixture->results));
    fixture->malformed_build = false;
    fixture->malformed_detail = 0;
    commit(fixture, recipes, "duplicate_counter");
    CHECK(finish(fixture) == TB_SYMBOL_SUCCESS);
    original = view(fixture, false).query.request;

    CHECK(tb_symbol_results_navigate(fixture->results, 0, false) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_results_close(fixture->results));
    CHECK(finish(fixture) == TB_SYMBOL_CANCELLED);
    CHECK(view(fixture, true).query.request == original);
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_STALE);
    commit(fixture, recipes, "duplicate_counter");
    CHECK(finish(fixture) == TB_SYMBOL_SUCCESS);

    TbSymbolEvidenceFact_t *fact;
    CHECK(tb_symbol_query_scope_evidence(fixture->captured, 0, &fact));
    CHECK(tb_symbol_evidence_withdraw(fact));
    TbSymbolMergedView_t unavailable;
    bool historical;
    CHECK(!tb_symbol_results_view(fixture->results, &unavailable, &historical));
    CHECK(!tb_symbol_results_close(fixture->results));
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_STALE);
    commit(fixture, recipes, "duplicate_counter");
    CHECK(finish(fixture) == TB_SYMBOL_SUCCESS);
    puts("PASS evidence/reply/publication peak exhaustion, cancelled navigation/history "
         "and dependent evidence withdrawal");
}


static void crash(Fixture_t *fixture, TbSymbolMatchText_t recipes[2], const char *executable,
                   const char *pid_path)
{
    uint64_t original = view(fixture, false).query.request;
    uint64_t process  = tb_symbol_helper_process_generation(fixture->helper);
    unsigned drops = fixture->drops;
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_SUCCESS);
    bool serviced = false;
    for (unsigned i = 0; i < 200000 && !serviced; ++i) {
        pump(fixture);
        CHECK(tb_symbol_results_step(fixture->results) == TB_SYMBOL_PENDING);
        TbSymbolHelperTiming_t timing;
        serviced = fixture->drops == drops + 2 &&
            tb_symbol_helper_timing(fixture->helper, fixture->result_ids.request, &timing) &&
            timing.serviced;
    }
    CHECK(serviced && tb_symbol_helper_jobs(fixture->helper));

    FILE *stream = fopen(pid_path, "r");
    long  child;
    CHECK(stream && fscanf(stream, "%ld", &child) == 1 && fclose(stream) == 0);
    CHECK(child > 1 && (long)(pid_t)child == child && child != (long)getpid());
    /* Only this harness's directly exec'd helper writes the private PID file. */
    CHECK(kill((pid_t)child, SIGKILL) == 0);
    TbSymbolOutcome_e outcome = finish(fixture);
    printf("helper death outcome=%u; channel=%s\n", (unsigned)outcome,
           tb_symbol_helper_error(fixture->helper));
    CHECK(outcome == TB_SYMBOL_OPERATIONAL_FAILURE || outcome == TB_SYMBOL_MALFORMED);
    CHECK(tb_symbol_helper_reaped_generation(fixture->helper) == process);
    CHECK(view(fixture, false).query.request == original);
    CHECK(!tb_symbol_helper_jobs(fixture->helper));
    worker(fixture, executable, true);
    CHECK(tb_symbol_helper_process_generation(fixture->helper) > process);
    CHECK(tb_symbol_results_navigate(fixture->results, 0, false) == TB_SYMBOL_SUCCESS);
    CHECK(finish(fixture) == TB_SYMBOL_STALE);
    CHECK(view(fixture, false).query.request == original);
    CHECK(tb_symbol_results_navigate(fixture->results, 0, true) == TB_SYMBOL_SUCCESS);
    CHECK(finish(fixture) == TB_SYMBOL_SUCCESS);
    CHECK(view(fixture, false).query.request == original);

    /* A reported frozen-backing integrity loss differs from worker failure:
     * dependent eligibility is withdrawn and cannot become history. */
    CHECK(tb_symbol_artifact_withdraw(fixture->artifacts, fixture->files[0].capture.content));
    TbSymbolMergedView_t unavailable;
    bool historical;
    CHECK(!tb_symbol_results_view(fixture->results, &unavailable, &historical));
    CHECK(!tb_symbol_results_close(fixture->results));
    tb_symbol_results_withdraw(fixture->results);
    CHECK(tb_symbol_query_scope_unregister(fixture->scopes, fixture->files[0].capture.context));
    commit(fixture, recipes, "duplicate_counter");
    CHECK(finish(fixture) == TB_SYMBOL_SUCCESS && view(fixture, false).total == 2);
    puts("PASS helper SIGKILL, confirmed reap, explicit reconstruction and integrity withdrawal");
}


int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--symbol-worker") == 0) {
        const char *path = getenv("TB_TEST_RESULTS_PID");
        if (path) {
            FILE *stream = fopen(path, "w");
            CHECK(stream && fprintf(stream, "%ld\n", (long)getpid()) > 0 && fclose(stream) == 0);
        }
        return tb_symbol_worker_main(3);
    }
    CHECK(argc == 3);
    char pid_path[] = "/tmp/tb-results-pid-XXXXXX";
    int  pid_file   = mkstemp(pid_path);

    CHECK(pid_file >= 0 && close(pid_file) == 0);
    CHECK(setenv("TB_TEST_RESULTS_PID", pid_path, 1) == 0);
    Fixture_t fixture = {0};
    setup(&fixture, argv[0]);
    TbSymbolMatchText_t recipes[2];
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    CHECK(view(&fixture, false).total == 0);
    admit(&fixture, &fixture.files[0], argv[1]);
    admit(&fixture, &fixture.files[1], argv[2]);
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t initial = view(&fixture, false);
    CHECK(initial.total == 4 && initial.end == 4);
    for (size_t i = 0; i < 2; ++i) {
        TbSymbolEvidenceFact_t *fact;
        TbSymbolEvidencePlan_t plan;
        const TbSymbolEvidenceClaim_t *claims;
        size_t count;
        CHECK(tb_symbol_query_scope_evidence(fixture.captured, i, &fact));
        CHECK(tb_symbol_evidence_view(fact, &plan, &claims, &count) && count == 1);
        CHECK(claims[0].kind == TB_SYMBOL_CLAIM_DISCOVERY_INVENTORY &&
              claims[0].selector == initial.query.request && claims[0].coverage == TB_SYMBOL_CLAIM_COMPLETE);
    }
    for (size_t i = 0; i < 4; ++i) {
        size_t               member;
        TbSymbolWindowView_t scope;
        TbSymbolWindowRow_t  row;
        CHECK(tb_symbol_results_row(fixture.results, i, &member, &scope, &row));
        CHECK(member < 2 && scope.cursor.capture.context == fixture.files[member].capture.context);
    }
    CHECK(tb_symbol_results_navigate(fixture.results, 0, false) == TB_SYMBOL_SUCCESS);
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    CHECK(view(&fixture, false).query.request == initial.query.request);
    worker(&fixture, argv[0], false);
    CHECK(view(&fixture, false).total == 4);
    worker(&fixture, argv[0], true);
    CHECK(tb_symbol_results_navigate(fixture.results, 0, false) == TB_SYMBOL_SUCCESS);
    CHECK(finish(&fixture) == TB_SYMBOL_STALE);
    CHECK(view(&fixture, false).total == 4);
    CHECK(tb_symbol_results_navigate(fixture.results, 0, true) == TB_SYMBOL_SUCCESS);
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t rebuilt = view(&fixture, false);
    CHECK(memcmp(initial.sequence, rebuilt.sequence, sizeof(initial.sequence)) == 0);
    fixture.fail_build = fixture.builds + 2;
    commit(&fixture, recipes, "different");
    CHECK(finish(&fixture) == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(view(&fixture, false).query.request == initial.query.request);
    fixture.fail_build      = 0;
    fixture.corrupt_receipt = true;
    commit(&fixture, recipes, "different");
    CHECK(finish(&fixture) == TB_SYMBOL_MALFORMED);
    CHECK(view(&fixture, false).total == 4);
    fixture.corrupt_receipt = false;
    commit(&fixture, recipes, "different");
    unsigned prior_builds = fixture.builds;
    for (unsigned i = 0; i < 100000 && fixture.builds == prior_builds; ++i) {
        pump(&fixture);
        CHECK(tb_symbol_results_step(fixture.results) == TB_SYMBOL_PENDING);
    }
    CHECK(fixture.builds > prior_builds);
    tb_symbol_results_cancel(fixture.results);
    CHECK(finish(&fixture) == TB_SYMBOL_CANCELLED);
    CHECK(view(&fixture, false).total == 4);
    size_t allowance       = fixture.frontend.limit;
    fixture.frontend.limit = fixture.frontend.used;
    CHECK(tb_symbol_results_navigate(fixture.results, 0, false) == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(view(&fixture, false).total == 4);
    fixture.frontend.limit = allowance;
    commit(&fixture, recipes, "different");
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    CHECK(view(&fixture, false).total == 4);
    fixture.wrong_sequence = true;
    CHECK(tb_symbol_results_navigate(fixture.results, 0, true) == TB_SYMBOL_SUCCESS);
    CHECK(finish(&fixture) == TB_SYMBOL_MALFORMED);
    bool unavailable;
    CHECK(!tb_symbol_results_view(fixture.results, &rebuilt, &unavailable));
    fixture.wrong_sequence = false;
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    for (unsigned i = 0; i < 20000; ++i) {
        pump(&fixture);
        if (tb_symbol_results_destroy(fixture.results)) {
            fixture.results = NULL;
            break;
        }
    }
    CHECK(!fixture.results);
    fixture.results = results_for(&fixture, 17);
    CHECK(fixture.results);
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    concurrent(&fixture);
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    pressure(&fixture, recipes);
    crash(&fixture, recipes, argv[0], pid_path);
    CHECK(tb_symbol_results_close(fixture.results));
    for (unsigned i = 0; i < 2; ++i)
        CHECK(tb_symbol_artifact_close(fixture.artifacts, fixture.files[i].capture.context));
    for (unsigned i = 0; i < 10000; ++i) {
        pump(&fixture);
        (void)tb_symbol_results_step(fixture.results);
        if (!tb_symbol_helper_jobs(fixture.helper) && !fixture.construction.used)
            break;
    }
    CHECK(view(&fixture, true).total == 2);
    CHECK(tb_symbol_results_navigate(fixture.results, 0, true) == TB_SYMBOL_STALE);
    tb_symbol_results_withdraw(fixture.results);
    bool historical;
    CHECK(!tb_symbol_results_view(fixture.results, &rebuilt, &historical));
    for (unsigned i = 0; i < 20000; ++i) {
        pump(&fixture);
        if (tb_symbol_results_destroy(fixture.results)) {
            fixture.results = NULL;
            break;
        }
    }
    CHECK(!fixture.results);
    worker(&fixture, argv[0], false);
    CHECK(tb_symbol_helper_destroy(fixture.helper));
    while (tb_symbol_evidence_collect(fixture.facts)) {
    }
    for (unsigned i = 0; i < 2; ++i) {
        File_t *file = &fixture.files[i];
        if (i != 0)
            CHECK(tb_symbol_query_scope_unregister(fixture.scopes, file->capture.context));
        TbSymbolArtifactCleanup_t cleanup;
        CHECK(tb_symbol_artifact_evict(fixture.artifacts, file->capture.content, &cleanup));
        CHECK(tb_symbol_storage_unlink(file->storage, cleanup.slot, &cleanup.key));
        CHECK(tb_symbol_artifact_backing_cleaned(fixture.artifacts, cleanup));
        CHECK(tb_symbol_storage_remove(file->storage));
        tb_symbol_storage_destroy(file->storage);
        free(file->encoded);
    }
    CHECK(tb_symbol_query_scopes_destroy(fixture.scopes));
    CHECK(tb_symbol_evidence_destroy(fixture.facts));
    CHECK(tb_symbol_companions_destroy(fixture.companions));
    CHECK(tb_symbol_artifacts_destroy(fixture.artifacts));
    CHECK(!fixture.frontend.used && !fixture.construction.used && !fixture.evidence.used &&
          !fixture.storage_account.used);
    printf("Owned allocation peaks: frontend=%zu evidence=%zu construction=%zu staging=%zu\n",
           fixture.frontend.peak, fixture.evidence.peak, fixture.construction.peak,
           fixture.storage_account.peak);
    CHECK(unlink(pid_path) == 0 && unsetenv("TB_TEST_RESULTS_PID") == 0);
    puts(
        "PASS atomic native combined publication, independent evidence, "
        "explicit restart reconstruction and history");

    return 0;
}
