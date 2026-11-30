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
    File_t                 files[2];
    unsigned               builds;
    unsigned               fail_build;
    bool                   corrupt_receipt;
    bool                   wrong_sequence;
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
    unsigned char receipt[TB_SYMBOL_DISCOVERY_RECEIPT_BYTES];
    if (result.outcome == TB_SYMBOL_SUCCESS && result.length == sizeof(receipt)) {
        ++fixture->builds;
        if (fixture->builds == fixture->fail_build) {
            result.outcome = TB_SYMBOL_RESOURCE_FAILURE;
            result.length  = 0;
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
    bool accepted = tb_symbol_results_receive(fixture->results, identity, result);
    if (accepted) {
        free(fixture->injected);
        fixture->injected = NULL;
    }

    return accepted;
}


static bool released(void *context, const TbSymbolWorkIdentity_t *identity, uint64_t generation)
{
    Fixture_t *fixture = context;

    return tb_symbol_results_released(fixture->results, identity, generation);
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


static TbSymbolResults_t *results(Fixture_t *fixture)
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
            .consumer     = 17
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
            .scopes      = 16
        });
    fixture->facts = tb_symbol_evidence_create(
        fixture->artifacts, &fixture->evidence_ids,
        (TbSymbolEvidenceBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence,
            .construction = &fixture->construction
        },
        (TbSymbolEvidenceLimits_t) {
            .facts        = 128,
            .builds       = 8,
            .claims       = 16,
            .dependencies = 128
        });
    fixture->scopes =
        tb_symbol_query_scopes_create(fixture->artifacts, fixture->companions, &fixture->frontend,
                                      (TbSymbolQueryScopeLimits_t) {
                                          .primaries = 8,
                                          .captures  = 16
                                      });
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    config.decoder_bytes     = 64 * 1024 * 1024;
    config.discovery_entries = 16;
    fixture->helper          = tb_symbol_helper_create(&config, &fixture->frontend);
    fixture->results = results(fixture);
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
    for (unsigned i = 0; i < 2; ++i) {
        recipes[i] =
            (TbSymbolMatchText_t) {
                .data  = fixture->files[i].encoded,
                .bytes = fixture->files[i].bytes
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


int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--symbol-worker") == 0)
        return tb_symbol_worker_main(3);
    CHECK(argc == 3);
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
    fixture.results = results(&fixture);
    CHECK(fixture.results);
    commit(&fixture, recipes, "duplicate_counter");
    CHECK(finish(&fixture) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_results_close(fixture.results));
    for (unsigned i = 0; i < 2; ++i)
        CHECK(tb_symbol_artifact_close(fixture.artifacts, fixture.files[i].capture.context));
    for (unsigned i = 0; i < 10000; ++i) {
        pump(&fixture);
        (void)tb_symbol_results_step(fixture.results);
        if (!tb_symbol_helper_jobs(fixture.helper) && !fixture.construction.used)
            break;
    }
    CHECK(view(&fixture, true).total == 4);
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
    puts(
        "PASS atomic native combined publication, independent evidence, "
        "explicit restart reconstruction and history");

    return 0;
}
