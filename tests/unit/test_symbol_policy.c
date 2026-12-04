#include "symbol/policy.h"
#include "../support/check.h"

#include <stdio.h>

int main(void)
{
    TbSymbolFrontendLimits_t limits;
    tb_symbol_frontend_limits_defaults(&limits);
    TbSymbolDiscoveryBuild_t recipe;
    tb_symbol_discovery_defaults(&recipe);
    TbSymbolDwarfCallableRequest_t callable;
    tb_symbol_callable_defaults(&callable);
    CHECK(!callable.type.names.sources && !callable.type.names.semantics &&
          callable.type.names.descriptor < 0);
    CHECK(callable.type.nodes > 0 && callable.parameters > 0 && callable.relationship_records > 0 &&
          callable.signature_bytes > 0 && callable.type.names.text_bytes > 0);
    CHECK(!tb_symbol_discovery_build_size(recipe));
    CHECK(!recipe.capture.context && !recipe.root && !recipe.provenance && !recipe.selection_count);
    recipe.handle = 1;
    recipe.capture = (TbSymbolArtifactCapture_t) {
        .context          = 1,
        .revision         = 1,
        .content          = 1,
        .content_revision = 1,
        .slot             = 1,
        .backing = {
            .bytes = 64,
            .key = {
                .device = 1,
                .inode  = 2
            }
        }
    };
    recipe.root_key = recipe.capture.backing.key;
    recipe.root = "/must-not-open";
    recipe.origin = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY;
    recipe.provenance = TB_SYMBOL_SEARCH_DWARF;
    CHECK(tb_symbol_discovery_build_size(recipe) >= TB_SYMBOL_DISCOVERY_BUILD_BYTES);
    recipe.line_fields = 0;
    CHECK(!tb_symbol_discovery_build_size(recipe));

    TbSymbolBudget_t frontend;
    TbSymbolBudget_t evidence;
    TbSymbolBudget_t construction;
    CHECK(tb_symbol_budget_init(&frontend, 128 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&evidence, 16 * 1024 * 1024, &frontend));
    CHECK(tb_symbol_budget_init_child(&construction, 16 * 1024 * 1024, &frontend));
    TbSymbolArtifactIds_t artifacts_ids = {0};
    TbSymbolCompanionIds_t companion_ids = {0};
    TbSymbolEvidenceIds_t evidence_ids = {0};
    TbSymbolResultIds_t result_ids = {0};
    TbSymbolArtifacts_t *artifacts = tb_symbol_artifacts_create(256 * 1024 * 1024, 1024 * 1024 * 1024,
                                                               &artifacts_ids, &frontend);
    CHECK(artifacts);
    TbSymbolCompanions_t *companions = tb_symbol_companions_create(artifacts, &companion_ids,
        (TbSymbolCompanionBudgets_t) {
            .frontend     = &frontend,
            .evidence     = &evidence,
            .construction = &construction
        }, limits.companions);
    TbSymbolEvidence_t *facts = tb_symbol_evidence_create(artifacts, &evidence_ids,
        (TbSymbolEvidenceBudgets_t) {
            .frontend     = &frontend,
            .evidence     = &evidence,
            .construction = &construction
        }, limits.evidence);
    TbSymbolQueryScopes_t *scopes = tb_symbol_query_scopes_create(artifacts, companions, &frontend,
                                                                 limits.scopes);
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    CHECK(tb_symbol_helper_config_valid(&config));
    TbSymbolHelper_t *helper = tb_symbol_helper_create(&config, &frontend);
    CHECK(companions && facts && scopes && helper);
    TbSymbolResults_t *results = tb_symbol_results_create((TbSymbolResultsConfig_t) {
        .helper       = helper,
        .artifacts    = artifacts,
        .evidence     = facts,
        .frontend     = &frontend,
        .construction = &construction,
        .identities   = &result_ids,
        .limits       = limits.results,
        .consumer     = 1
    });
    CHECK(results && frontend.used < 1024 * 1024);
    CHECK(tb_symbol_helper_state(helper) == TB_SYMBOL_HELPER_IDLE);
    CHECK(tb_symbol_results_destroy(results));
    CHECK(tb_symbol_helper_destroy(helper));
    CHECK(tb_symbol_query_scopes_destroy(scopes));
    CHECK(tb_symbol_evidence_destroy(facts));
    CHECK(tb_symbol_companions_destroy(companions));
    CHECK(tb_symbol_artifacts_destroy(artifacts));
    CHECK(!frontend.used && !evidence.used && !construction.used && frontend.peak < 1024 * 1024);
    puts("PASS inert metadata defaults, finite owner capacities, lazy allocation and complete cleanup");

    return 0;
}
