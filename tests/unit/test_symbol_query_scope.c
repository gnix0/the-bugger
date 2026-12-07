#define _POSIX_C_SOURCE 200809L
#include "symbol/query_scope.h"
#include "symbol/runtime.h"
#include "symbol/runtime_images.h"
#include "../support/check.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned allocation;
static unsigned fail_at;

void *__real_calloc(size_t count, size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);

void *__wrap_calloc(size_t count, size_t bytes)
{
    return ++allocation == fail_at ? NULL : __real_calloc(count, bytes);
}


typedef struct {
    char                 path[64];
    uint64_t             context;
    uint64_t             content;
    TbSymbolStorageKey_t key;
} File_t;

typedef struct {
    TbSymbolBudget_t       frontend;
    TbSymbolBudget_t       evidence;
    TbSymbolBudget_t       construction;
    TbSymbolArtifactIds_t  artifact_ids;
    TbSymbolCompanionIds_t companion_ids;
    TbSymbolEvidenceIds_t  evidence_ids;
    TbSymbolArtifacts_t   *artifacts;
    TbSymbolCompanions_t  *companions;
    TbSymbolEvidence_t    *facts;
    TbSymbolQueryScopes_t *scopes;
    File_t                 files[4];
    size_t                 file_count;
    uint64_t               sequence;
} Fixture_t;

static TbSymbolWorkIdentity_t work(Fixture_t *fixture)
{
    return (TbSymbolWorkIdentity_t) {
        .request    = ++fixture->sequence,
        .consumer   = 17,
        .revision   = 3,
        .generation = 9
    };
}


static void start(Fixture_t *fixture)
{
    *fixture = (Fixture_t) {0};
    CHECK(tb_symbol_budget_init(&fixture->frontend, 4 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&fixture->evidence, 2 * 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&fixture->construction, 256 * 1024, &fixture->frontend));
    fixture->artifacts = tb_symbol_artifacts_create(16, 128, &fixture->artifact_ids, &fixture->frontend);
    fixture->companions = tb_symbol_companions_create(fixture->artifacts, &fixture->companion_ids,
        (TbSymbolCompanionBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence,
            .construction = &fixture->construction
        }, (TbSymbolCompanionLimits_t) {
            .facts       = 16,
            .inspections = 4,
            .attachments = 4,
            .scopes      = 16
        });
    fixture->facts = tb_symbol_evidence_create(fixture->artifacts, &fixture->evidence_ids,
        (TbSymbolEvidenceBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence,
            .construction = &fixture->construction
        }, (TbSymbolEvidenceLimits_t) {
            .facts        = 256,
            .builds       = 8,
            .claims       = 16,
            .dependencies = 128
        });
    fixture->scopes = tb_symbol_query_scopes_create(fixture->artifacts, fixture->companions,
        &fixture->frontend, (TbSymbolQueryScopeLimits_t) {
            .primaries = 8,
            .captures  = 8
        });
    CHECK(fixture->artifacts && fixture->companions && fixture->facts && fixture->scopes);
}


static File_t *admit(Fixture_t *fixture)
{
    CHECK(fixture->file_count < 4);
    File_t *file = &fixture->files[fixture->file_count++];
    CHECK(snprintf(file->path, sizeof(file->path), "/tmp/tb-query-scope-XXXXXX") > 0);
    int writer = mkstemp(file->path);
    CHECK(writer >= 0 && write(writer, "abcd", 4) == 4 && fchmod(writer, 0400) == 0 && close(writer) == 0);
    int descriptor = open(file->path, O_RDONLY | O_CLOEXEC);
    struct stat info;
    CHECK(descriptor >= 0 && fstat(descriptor, &info) == 0);
    file->key = (TbSymbolStorageKey_t) {
        .device = (uint64_t)info.st_dev,
        .inode  = (uint64_t)info.st_ino
    };
    file->context = tb_symbol_artifact_prepare(fixture->artifacts, "identical origin spelling");
    CHECK(file->context);
    CHECK(tb_symbol_artifact_offer(fixture->artifacts, file->context, (TbSymbolAcquireOffer_t) {
        .bytes = 4,
        .key   = file->key
    }) == TB_SYMBOL_SUCCESS);
    TbSymbolAcquiredBytes_t bytes = {
        .bytes      = 4,
        .descriptor = descriptor,
        .key        = file->key
    };
    CHECK(tb_symbol_artifact_accept(fixture->artifacts, file->context, &bytes) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_artifact_publish(fixture->artifacts, file->context));
    TbSymbolArtifactInfo_t artifact;
    CHECK(tb_symbol_artifact_info(fixture->artifacts, file->context, &artifact));
    file->content = artifact.content;

    return file;
}


static void collect(Fixture_t *fixture)
{
    unsigned steps = 0;
    while (tb_symbol_evidence_collect(fixture->facts))
        CHECK(++steps < 100000);
}


static void finish(Fixture_t *fixture)
{
    fail_at = 0;
    collect(fixture);
    for (size_t i = 0; i < fixture->file_count; ++i) {
        File_t *file = &fixture->files[i];
        (void)tb_symbol_query_scope_unregister(fixture->scopes, file->context);
        TbSymbolArtifactInfo_t info;
        if (tb_symbol_artifact_info(fixture->artifacts, file->context, &info))
            CHECK(tb_symbol_artifact_close(fixture->artifacts, file->context));

        TbSymbolArtifactCleanup_t cleanup;
        CHECK(tb_symbol_artifact_evict(fixture->artifacts, file->content, &cleanup));
        CHECK(unlink(file->path) == 0);
        CHECK(tb_symbol_artifact_backing_cleaned(fixture->artifacts, cleanup));
    }
    CHECK(tb_symbol_query_scopes_destroy(fixture->scopes));
    CHECK(tb_symbol_evidence_destroy(fixture->facts));
    CHECK(tb_symbol_companions_destroy(fixture->companions));
    CHECK(tb_symbol_artifacts_destroy(fixture->artifacts));
    CHECK(!fixture->frontend.used && !fixture->evidence.used && !fixture->construction.used);
}


static TbSymbolEvidenceClaim_t claim(File_t *file)
{
    return (TbSymbolEvidenceClaim_t) {
        .kind          = TB_SYMBOL_CLAIM_DISCOVERY_INVENTORY,
        .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
        .section       = 2,
        .offset        = 1,
        .length        = 2,
        .section_bytes = 4,
        .record = {
            .content_id    = file->content,
            .kind          = TB_SYMBOL_RECORD_DIE,
            .section_index = 2,
            .unit_offset   = 0,
            .record_offset = 1
        }
    };
}


static TbSymbolEvidenceFact_t *fact(Fixture_t *fixture, File_t *file, TbSymbolEvidenceFact_t **dependencies,
    size_t dependency_count)
{
    TbSymbolEvidenceClaim_t claims[] = {claim(file)};
    TbSymbolEvidenceBuild_t *build = NULL;
    TbSymbolEvidencePlan_t plan;
    TbSymbolWorkIdentity_t identity = work(fixture);
    CHECK(tb_symbol_evidence_begin(fixture->facts, (TbSymbolEvidenceRequest_t) {
        .context            = file->context,
        .request            = identity,
        .process_generation = 12,
        .claims             = claims,
        .claim_count        = 1,
        .dependencies       = dependencies,
        .dependency_count   = dependency_count
    }, &plan, &build) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    unsigned steps = 0;
    do {
        outcome = tb_symbol_evidence_step(build, 1);
        CHECK(++steps < 50000);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);

    TbSymbolEvidenceFact_t *result = NULL;
    TbSymbolEvidencePlan_t wrong = plan;
    ++wrong.request.revision;
    CHECK(tb_symbol_evidence_finish(build, wrong, TB_SYMBOL_SUCCESS, &result) == TB_SYMBOL_STALE);
    CHECK(!result);
    wrong = plan;
    ++wrong.process_generation;
    CHECK(tb_symbol_evidence_finish(build, wrong, TB_SYMBOL_SUCCESS, &result) == TB_SYMBOL_STALE);
    CHECK(!result);
    wrong = plan;
    ++wrong.capture.slot;
    CHECK(tb_symbol_evidence_finish(build, wrong, TB_SYMBOL_SUCCESS, &result) == TB_SYMBOL_STALE);
    CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &result) == TB_SYMBOL_SUCCESS);
    CHECK(result && tb_symbol_evidence_current(result));
    claims[0].offset = 99;
    const TbSymbolEvidenceClaim_t *owned;
    size_t count;
    CHECK(tb_symbol_evidence_view(result, &plan, &owned, &count) && count == 1 && owned[0].offset == 1);
    CHECK(plan.identity && plan.process_generation == 12 && plan.request.request == identity.request);

    return result;
}


static TbSymbolQueryScope_t *capture(Fixture_t *fixture, uint64_t selected, TbSymbolCompanionOrigin_e origin)
{
    TbSymbolQueryScope_t *scope = NULL;
    CHECK(tb_symbol_query_scope_begin(fixture->scopes, (TbSymbolQueryScopeRequest_t) {
        .selected = selected,
        .origin   = origin,
        .identity = work(fixture)
    }, &scope) ==
          TB_SYMBOL_SUCCESS);
    size_t unavailable = 123;
    CHECK(!tb_symbol_query_scope_count(scope, &unavailable) && unavailable == 123);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_query_scope_step(scope);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_query_scope_current(scope));

    return scope;
}


static void discard(TbSymbolQueryScope_t *scope)
{
    while (!tb_symbol_query_scope_discard(scope)) {}
}


static void fixed_membership(void)
{
    Fixture_t fixture;
    start(&fixture);
    TbSymbolQueryScope_t *empty = capture(&fixture, 0, TB_SYMBOL_COMPANION_ORIGIN_ALL);
    size_t count;
    CHECK(tb_symbol_query_scope_count(empty, &count) && count == 0);
    CHECK(tb_symbol_query_scope_evidenced(empty));
    File_t *left = admit(&fixture);
    File_t *right = admit(&fixture);
    CHECK(left->context != right->context && left->content != right->content);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, right->context) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, left->context) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, left->context) == TB_SYMBOL_UNSUPPORTED);
    CHECK(tb_symbol_query_scope_current(empty));
    discard(empty);

    TbSymbolQueryScope_t *combined = capture(&fixture, 0, TB_SYMBOL_COMPANION_ORIGIN_ALL);
    CHECK(tb_symbol_query_scope_count(combined, &count) && count == 2);
    TbSymbolCompanionScopeMember_t member;
    CHECK(tb_symbol_query_scope_member(combined, 0, &member) && member.capture.context == left->context);
    CHECK(tb_symbol_query_scope_member(combined, 1, &member) && member.capture.context == right->context);
    CHECK(!tb_symbol_query_scope_evidenced(combined));
    TbSymbolEvidenceFact_t *left_fact = fact(&fixture, left, NULL, 0);
    TbSymbolEvidenceFact_t *right_fact = fact(&fixture, right, NULL, 0);
    CHECK(tb_symbol_query_scope_bind(combined, 0, right_fact) == TB_SYMBOL_STALE);
    CHECK(tb_symbol_query_scope_bind(combined, 0, left_fact) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_bind(combined, 0, left_fact) == TB_SYMBOL_UNSUPPORTED);
    CHECK(tb_symbol_query_scope_bind(combined, 1, right_fact) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_evidenced(combined));
    TbSymbolEvidenceFact_t *borrowed = NULL;
    CHECK(tb_symbol_query_scope_evidence(combined, 0, &borrowed) && borrowed == left_fact);
    CHECK(!tb_symbol_query_scope_evidence(combined, 2, &borrowed));
    tb_symbol_evidence_release(left_fact);
    tb_symbol_evidence_release(right_fact);
    collect(&fixture);
    CHECK(tb_symbol_query_scope_evidenced(combined));

    File_t *later = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, later->context) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_count(combined, &count) && count == 2);
    TbSymbolQueryScope_t *selected = capture(&fixture, later->context, TB_SYMBOL_COMPANION_ORIGIN_ALL);
    TbSymbolQueryScope_t *no_companion =
        capture(&fixture, left->context, TB_SYMBOL_COMPANION_ORIGIN_COMPANION);
    CHECK(tb_symbol_query_scope_count(no_companion, &count) && count == 0);
    CHECK(tb_symbol_query_scope_evidenced(no_companion));
    discard(no_companion);

    CHECK(tb_symbol_query_scope_unregister(fixture.scopes, left->context));
    CHECK(!tb_symbol_query_scope_current(combined) && tb_symbol_query_scope_current(selected));
    CHECK(tb_symbol_query_scope_register(fixture.scopes, left->context) == TB_SYMBOL_SUCCESS);
    CHECK(!tb_symbol_query_scope_current(combined));
    discard(combined);
    discard(selected);
    finish(&fixture);
}


static void revisions_and_withdrawal(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, file->context) == TB_SYMBOL_SUCCESS);
    TbSymbolQueryScope_t *old = capture(&fixture, file->context, TB_SYMBOL_COMPANION_ORIGIN_ALL);
    TbSymbolEvidenceFact_t *base = fact(&fixture, file, NULL, 0);
    TbSymbolArtifactInfo_t info;
    CHECK(tb_symbol_artifact_info(fixture.artifacts, file->context, &info));
    CHECK(tb_symbol_artifact_revise(fixture.artifacts, file->context, info.revision));
    CHECK(!tb_symbol_query_scope_current(old) && tb_symbol_evidence_current(base));
    TbSymbolQueryScope_t *fresh = capture(&fixture, file->context, TB_SYMBOL_COMPANION_ORIGIN_ALL);
    CHECK(tb_symbol_query_scope_bind(fresh, 0, base) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_evidenced(fresh));
    TbSymbolEvidenceFact_t *middle = fact(&fixture, file, &base, 1);
    TbSymbolEvidenceFact_t *dependencies[] = {middle, base, middle};
    TbSymbolEvidenceFact_t *last = fact(&fixture, file, dependencies, 3);
    CHECK(tb_symbol_evidence_withdraw(base));
    CHECK(!tb_symbol_evidence_withdraw(base));
    CHECK(!tb_symbol_evidence_current(middle) && !tb_symbol_evidence_current(last));
    CHECK(!tb_symbol_query_scope_current(fresh));
    TbSymbolEvidenceFact_t *unrelated = fact(&fixture, file, NULL, 0);
    CHECK(tb_symbol_evidence_current(unrelated));
    CHECK(tb_symbol_artifact_withdraw(fixture.artifacts, file->content));
    CHECK(!tb_symbol_evidence_current(unrelated));
    tb_symbol_evidence_release(base);
    tb_symbol_evidence_release(middle);
    tb_symbol_evidence_release(last);
    tb_symbol_evidence_release(unrelated);
    discard(old);
    discard(fresh);
    finish(&fixture);
}


static void construction_changes(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, file->context) == TB_SYMBOL_SUCCESS);
    TbSymbolQueryScope_t *scope = NULL;
    CHECK(tb_symbol_query_scope_begin(fixture.scopes, (TbSymbolQueryScopeRequest_t) {
        .selected = 0,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
        .identity = work(&fixture)
    }, &scope) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_step(scope) == TB_SYMBOL_PENDING);
    File_t *later = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, later->context) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_step(scope) == TB_SYMBOL_STALE);
    size_t count;
    CHECK(!tb_symbol_query_scope_count(scope, &count));
    discard(scope);

    CHECK(tb_symbol_query_scope_begin(fixture.scopes, (TbSymbolQueryScopeRequest_t) {
        .selected = file->context,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
        .identity = work(&fixture)
    }, &scope) == TB_SYMBOL_SUCCESS);
    TbSymbolArtifactInfo_t info;
    CHECK(tb_symbol_artifact_info(fixture.artifacts, file->context, &info));
    CHECK(tb_symbol_artifact_revise(fixture.artifacts, file->context, info.revision));
    CHECK(tb_symbol_query_scope_step(scope) == TB_SYMBOL_STALE);
    discard(scope);

    scope = capture(&fixture, file->context, TB_SYMBOL_COMPANION_ORIGIN_PRIMARY);
    TbSymbolWorkIdentity_t identity;
    CHECK(tb_symbol_query_scope_request(scope, &identity) && identity.consumer == 17);
    CHECK(tb_symbol_artifact_close(fixture.artifacts, file->context));
    CHECK(!tb_symbol_query_scope_current(scope));
    discard(scope);
    finish(&fixture);
}


static void evidence_failures(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    TbSymbolEvidenceClaim_t claims[2] = {claim(file), claim(file)};
    for (unsigned mode = 0; mode < 15; ++mode) {
        TbSymbolEvidenceClaim_t saved = claims[1];
        TbSymbolEvidenceRequest_t request = {
            .context            = file->context,
            .request            = work(&fixture),
            .process_generation = 12,
            .claims             = claims,
            .claim_count        = 2
        };
        switch (mode) {
        case 0: claims[1].length = 99; break;
        case 1: claims[1].offset = UINT64_MAX; break;
        case 2: claims[1].kind = (TbSymbolEvidenceKind_e)99; break;
        case 3: claims[1].coverage = (TbSymbolEvidenceCoverage_e)99; break;
        case 4: claims[1].record.content_id++; break;
        case 5: claims[1].record.section_index++; break;
        case 6: claims[1].record.kind = TB_SYMBOL_RECORD_INVALID; break;
        case 7: break;
        case 8: break;
        case 9: claims[1].coverage = TB_SYMBOL_CLAIM_UNSUPPORTED; break;
        case 10: claims[1].coverage = TB_SYMBOL_CLAIM_PARTIAL; break;
        case 11: claims[1].coverage = TB_SYMBOL_CLAIM_ABSENT; break;
        case 12: claims[1].record.record_offset = 99; break;
        case 13: claims[1].record.unit_offset = 2; break;
        case 14: claims[1].record.kind = (TbSymbolRecordKind_e)99; break;
        }
        TbSymbolEvidenceBuild_t *build = NULL;
        TbSymbolEvidencePlan_t plan;
        size_t before = fixture.frontend.used;
        CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &build) == TB_SYMBOL_SUCCESS);
        CHECK(tb_symbol_evidence_step(build, 1) == TB_SYMBOL_PENDING);
        CHECK(!tb_symbol_evidence_destroy(fixture.facts));
        if (mode == 7)
            tb_symbol_evidence_cancel(build);
        TbSymbolOutcome_e outcome = tb_symbol_evidence_step(build, 256);
        CHECK(outcome == (mode < 7 || mode >= 12 ? TB_SYMBOL_MALFORMED :
              mode == 7 ? TB_SYMBOL_CANCELLED : TB_SYMBOL_SUCCESS));
        TbSymbolEvidenceFact_t *result = NULL;
        if (mode == 8) {
            CHECK(tb_symbol_artifact_revise(fixture.artifacts, file->context, plan.capture.revision));
            CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &result) ==
                  TB_SYMBOL_STALE);
        } else {
            CHECK(tb_symbol_evidence_finish(build, plan,
                  TB_SYMBOL_SUCCESS, &result) == outcome);
        }
        CHECK((result != NULL) == (mode >= 9 && mode < 12));
        tb_symbol_evidence_release(result);
        collect(&fixture);
        CHECK(fixture.frontend.used == before);
        claims[1] = saved;
    }
    finish(&fixture);
}


static void allocation_failures(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, file->context) == TB_SYMBOL_SUCCESS);
    TbSymbolEvidenceFact_t *base = fact(&fixture, file, NULL, 0);
    size_t before = fixture.frontend.used;
    bool succeeded = false;
    for (unsigned point = 1; point < 16 && !succeeded; ++point) {
        TbSymbolEvidenceClaim_t claims[] = {claim(file)};
        TbSymbolEvidenceRequest_t request = {
            .context            = file->context,
            .request            = work(&fixture),
            .process_generation = 12,
            .claims             = claims,
            .claim_count        = 1,
            .dependencies       = &base,
            .dependency_count   = 1
        };
        TbSymbolEvidenceBuild_t *build = NULL;
        TbSymbolEvidencePlan_t plan;
        allocation = 0;
        fail_at = point;
        TbSymbolOutcome_e outcome = tb_symbol_evidence_begin(fixture.facts, request, &plan, &build);
        fail_at = 0;
        if (outcome == TB_SYMBOL_SUCCESS) {
            while ((outcome = tb_symbol_evidence_step(build, 1)) == TB_SYMBOL_PENDING) {}
            CHECK(outcome == TB_SYMBOL_SUCCESS);
            succeeded = true;
            tb_symbol_evidence_discard(build);
        } else {
            CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE);
            CHECK(!build);
        }
        collect(&fixture);
        CHECK(fixture.frontend.used == before && tb_symbol_evidence_current(base));
    }
    CHECK(succeeded);

    succeeded = false;
    for (unsigned point = 1; point < 16 && !succeeded; ++point) {
        TbSymbolQueryScope_t *scope = NULL;
        allocation = 0;
        fail_at = point;
        TbSymbolOutcome_e outcome = tb_symbol_query_scope_begin(fixture.scopes,
            (TbSymbolQueryScopeRequest_t) {
                .selected = 0,
                .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
                .identity = work(&fixture)
            }, &scope);
        while (outcome == TB_SYMBOL_SUCCESS || outcome == TB_SYMBOL_PENDING) {
            outcome = tb_symbol_query_scope_step(scope);
            if (outcome != TB_SYMBOL_PENDING)
                break;
        }
        fail_at = 0;
        succeeded = outcome == TB_SYMBOL_SUCCESS;
        CHECK(succeeded || outcome == TB_SYMBOL_RESOURCE_FAILURE);
        discard(scope);
        CHECK(fixture.frontend.used == before);
    }
    CHECK(succeeded);
    tb_symbol_evidence_release(base);
    finish(&fixture);
}


static void deep_dependencies(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    TbSymbolEvidenceFact_t *facts[129];
    facts[0] = fact(&fixture, file, NULL, 0);
    for (size_t i = 1; i < 129; ++i)
        facts[i] = fact(&fixture, file, &facts[i - 1], 1);

    TbSymbolEvidenceClaim_t claims[] = {claim(file)};
    TbSymbolEvidenceBuild_t *overflow = NULL;
    TbSymbolEvidencePlan_t plan;
    TbSymbolEvidenceRequest_t request = {
        .context            = file->context,
        .request            = work(&fixture),
        .process_generation = 12,
        .claims             = claims,
        .claim_count        = 1,
        .dependencies       = &facts[128],
        .dependency_count   = 1
    };
    CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &overflow) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_evidence_step(overflow, 256);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE);
    TbSymbolEvidenceFact_t *result = NULL;
    CHECK(tb_symbol_evidence_finish(overflow, plan, TB_SYMBOL_SUCCESS, &result) == outcome);
    CHECK(!result);
    collect(&fixture);
    CHECK(tb_symbol_evidence_current(facts[128]));
    CHECK(tb_symbol_evidence_withdraw(facts[0]));
    CHECK(!tb_symbol_evidence_current(facts[128]));
    for (size_t i = 0; i < 129; ++i)
        tb_symbol_evidence_release(facts[i]);

    collect(&fixture);
    CHECK(!fixture.evidence.used);
    finish(&fixture);
}


static void limits_and_budgets(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, file->context) == TB_SYMBOL_SUCCESS);
    TbSymbolEvidenceClaim_t claims[] = {claim(file)};
    TbSymbolEvidenceRequest_t request = {
        .context            = file->context,
        .request            = work(&fixture),
        .process_generation = 12,
        .claims             = claims,
        .claim_count        = 1
    };
    TbSymbolEvidenceBuild_t *build;
    TbSymbolEvidencePlan_t plan;
    size_t baseline = fixture.frontend.used;
    CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &build) == TB_SYMBOL_SUCCESS);
    size_t peak = fixture.frontend.used - baseline;
    size_t evidence_bytes = fixture.evidence.used;
    size_t construction_bytes = fixture.construction.used;
    CHECK(tb_symbol_evidence_step(build, 0) == TB_SYMBOL_MALFORMED);
    CHECK(tb_symbol_evidence_step(build, 257) == TB_SYMBOL_MALFORMED);
    TbSymbolEvidenceFact_t *result = NULL;
    CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_PENDING, &result) ==
          TB_SYMBOL_MALFORMED);
    CHECK(tb_symbol_evidence_step(build, 256) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &result) == TB_SYMBOL_SUCCESS);
    tb_symbol_evidence_release(result);
    collect(&fixture);
    CHECK(fixture.frontend.used == baseline);

    TbSymbolBudget_t *accounts[] = {&fixture.frontend, &fixture.evidence, &fixture.construction};
    size_t amounts[] = {peak, evidence_bytes, construction_bytes};
    for (size_t i = 0; i < 3; ++i) {
        size_t old_limit = accounts[i]->limit;
        accounts[i]->limit = accounts[i]->used + amounts[i] - 1;
        build = NULL;
        CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &build) == TB_SYMBOL_RESOURCE_FAILURE);
        CHECK(!build);
        collect(&fixture);
        CHECK(fixture.frontend.used == baseline);
        accounts[i]->limit = accounts[i]->used + amounts[i];
        CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &build) == TB_SYMBOL_SUCCESS);
        tb_symbol_evidence_cancel(build);
        result = NULL;
        CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &result) ==
              TB_SYMBOL_CANCELLED);
        CHECK(!result);
        collect(&fixture);
        accounts[i]->limit = old_limit;
        CHECK(fixture.frontend.used == baseline);
    }

    TbSymbolEvidenceBuild_t *pending[8];
    for (size_t i = 0; i < 8; ++i) {
        request.request = work(&fixture);
        CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &pending[i]) == TB_SYMBOL_SUCCESS);
    }
    build = NULL;
    CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &build) == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(!build);
    for (size_t i = 0; i < 8; ++i)
        tb_symbol_evidence_discard(pending[i]);
    collect(&fixture);
    CHECK(fixture.frontend.used == baseline);

    TbSymbolQueryScope_t *scopes[8];
    for (size_t i = 0; i < 8; ++i)
        scopes[i] = capture(&fixture, file->context, TB_SYMBOL_COMPANION_ORIGIN_ALL);
    TbSymbolQueryScope_t *rejected = NULL;
    CHECK(tb_symbol_query_scope_begin(fixture.scopes, (TbSymbolQueryScopeRequest_t) {
        .selected = 0,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
        .identity = work(&fixture)
    }, &rejected) == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(!rejected);
    for (size_t i = 0; i < 8; ++i)
        discard(scopes[i]);
    CHECK(fixture.frontend.used == baseline);
    printf("evidence exact/one-under peak: frontend=%zu evidence=%zu construction=%zu bytes\n",
           peak, evidence_bytes, construction_bytes);
    finish(&fixture);
}


static void cancellation_and_late_failure(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    TbSymbolEvidenceFact_t *base = fact(&fixture, file, NULL, 0);
    TbSymbolEvidenceClaim_t claims[] = {claim(file), claim(file)};
    size_t baseline = fixture.frontend.used;
    for (unsigned checkpoint = 0; checkpoint < 12; ++checkpoint) {
        TbSymbolEvidenceRequest_t request = {
            .context            = file->context,
            .request            = work(&fixture),
            .process_generation = 12,
            .claims             = claims,
            .claim_count        = 2,
            .dependencies       = &base,
            .dependency_count   = 1
        };
        TbSymbolEvidencePlan_t plan;
        TbSymbolEvidenceBuild_t *build;
        CHECK(tb_symbol_evidence_begin(fixture.facts, request, &plan, &build) == TB_SYMBOL_SUCCESS);
        for (unsigned step = 0; step < checkpoint; ++step) {
            TbSymbolOutcome_e outcome = tb_symbol_evidence_step(build, 1);
            CHECK(outcome == TB_SYMBOL_PENDING || outcome == TB_SYMBOL_SUCCESS);
        }
        tb_symbol_evidence_cancel(build);
        TbSymbolEvidenceFact_t *result = NULL;
        CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &result) ==
              TB_SYMBOL_CANCELLED);
        CHECK(!result);
        collect(&fixture);
        CHECK(fixture.frontend.used == baseline && tb_symbol_evidence_current(base));
    }

    TbSymbolEvidenceRequest_t late = {
        .context            = file->context,
        .request            = work(&fixture),
        .process_generation = 12,
        .claims             = claims,
        .claim_count        = 2,
        .dependencies       = &base,
        .dependency_count   = 1
    };
    TbSymbolEvidencePlan_t plan;
    TbSymbolEvidenceBuild_t *build;
    CHECK(tb_symbol_evidence_begin(fixture.facts, late, &plan, &build) == TB_SYMBOL_SUCCESS);
    while (tb_symbol_evidence_step(build, 256) == TB_SYMBOL_PENDING) {}
    CHECK(tb_symbol_evidence_withdraw(base));
    TbSymbolEvidenceFact_t *result = NULL;
    CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &result) == TB_SYMBOL_STALE);
    CHECK(!result);
    collect(&fixture);
    fixture.evidence_ids.sequence = UINT64_MAX;
    CHECK(tb_symbol_evidence_begin(fixture.facts, late, &plan, &build) == TB_SYMBOL_RESOURCE_FAILURE);

    CHECK(tb_symbol_query_scope_register(fixture.scopes, file->context) == TB_SYMBOL_SUCCESS);
    File_t *second = admit(&fixture);
    CHECK(tb_symbol_query_scope_register(fixture.scopes, second->context) == TB_SYMBOL_SUCCESS);
    for (unsigned checkpoint = 0; checkpoint < 4; ++checkpoint) {
        TbSymbolQueryScope_t *scope;
        CHECK(tb_symbol_query_scope_begin(fixture.scopes, (TbSymbolQueryScopeRequest_t) {
            .selected = 0,
            .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
            .identity = work(&fixture)
        }, &scope) == TB_SYMBOL_SUCCESS);
        for (unsigned i = 0; i < checkpoint; ++i) {
            TbSymbolOutcome_e outcome = tb_symbol_query_scope_step(scope);
            CHECK(outcome == TB_SYMBOL_PENDING || outcome == TB_SYMBOL_SUCCESS);
        }
        tb_symbol_query_scope_cancel(scope);
        size_t count;
        CHECK(!tb_symbol_query_scope_count(scope, &count));
        CHECK(tb_symbol_query_scope_step(scope) == TB_SYMBOL_CANCELLED);
        discard(scope);
    }

    TbSymbolQueryScope_t *scope;
    CHECK(tb_symbol_query_scope_begin(fixture.scopes, (TbSymbolQueryScopeRequest_t) {
        .selected = 0,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
        .identity = work(&fixture)
    }, &scope) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_query_scope_step(scope) == TB_SYMBOL_PENDING);
    CHECK(tb_symbol_artifact_close(fixture.artifacts, second->context));
    CHECK(tb_symbol_query_scope_step(scope) == TB_SYMBOL_STALE);
    size_t count;
    CHECK(!tb_symbol_query_scope_count(scope, &count));
    discard(scope);
    tb_symbol_evidence_release(base);
    finish(&fixture);
}


static TbSymbolEvidenceFact_t *location_fact(Fixture_t *fixture, File_t *file, TbSymbolEvidenceFact_t *base)
{
    TbSymbolEvidenceClaim_t selected = claim(file);
    selected.kind = TB_SYMBOL_CLAIM_LOCATION;
    selected.selector = TB_SYMBOL_PREPARE_DATA;
    TbSymbolEvidenceBuild_t *build;
    TbSymbolEvidencePlan_t plan;
    CHECK(tb_symbol_evidence_begin(fixture->facts, (TbSymbolEvidenceRequest_t) {
        .context            = file->context,
        .request            = work(fixture),
        .process_generation = 12,
        .claims             = &selected,
        .claim_count        = 1,
        .dependencies       = &base,
        .dependency_count   = 1
    }, &plan, &build) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    unsigned steps = 0;
    do {
        outcome = tb_symbol_evidence_step(build, 256);
        CHECK(++steps < 1000);
    } while (outcome == TB_SYMBOL_PENDING);

    TbSymbolEvidenceFact_t *support;
    CHECK(tb_symbol_evidence_finish(build, plan, outcome, &support) == TB_SYMBOL_SUCCESS);
    return support;
}


typedef struct {
    TbSymbolRuntimeContext_t current;
    unsigned authorizations;
    bool authorized;
} RuntimeFixture_t;


static bool current_runtime(void *context, const TbSymbolRuntimeBinding_t *binding,
    TbSymbolRuntimeContext_t *current)
{
    RuntimeFixture_t *fixture = context;
    CHECK(binding->correspondence == 41 && binding->instance_evidence == 42 && binding->mapping_evidence == 43);
    *current = fixture->current;
    return true;
}


static bool authorize_runtime(void *context, const TbSymbolRuntimeLocation_t *location)
{
    RuntimeFixture_t *fixture = context;
    CHECK(location->address == 0x8020 && location->bytes == 4);
    ++fixture->authorizations;
    return fixture->authorized;
}


static void prepared_runtime(void)
{
    Fixture_t fixture;
    start(&fixture);
    File_t *file = admit(&fixture);
    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init_child(&account, 16384, &fixture.frontend));
    uint64_t identities = 0;
    TbSymbolPrepared_t *owner = tb_symbol_prepared_create(&fixture.frontend, &account, &identities);
    CHECK(owner);
    TbSymbolEvidenceFact_t *base = fact(&fixture, file, NULL, 0);
    TbSymbolEvidenceFact_t *support = location_fact(&fixture, file, base);
    TbSymbolEvidencePlan_t plan;
    const TbSymbolEvidenceClaim_t *claims;
    size_t count;
    CHECK(tb_symbol_evidence_view(support, &plan, &claims, &count) && count == 1);
    TbSymbolPreparedRequest_t request = {
        .location = {
            .record  = claims[0].record,
            .kind    = TB_SYMBOL_PREPARE_DATA,
            .section = 7,
            .address = 0x1020,
            .bytes   = 4
        },
        .action  = TB_SYMBOL_PREPARE_WATCH,
        .support = support
    };
    size_t before = account.used;
    fail_at = allocation + 1;
    TbSymbolPreparedFact_t *prepared = NULL;
    CHECK(tb_symbol_prepared_publish(owner, request, &prepared) == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(!prepared && account.used == before);
    fail_at = 0;
    CHECK(tb_symbol_prepared_publish(owner, request, &prepared) == TB_SYMBOL_SUCCESS);
    CHECK(!tb_symbol_prepared_destroy(owner));
    TbSymbolPreparedView_t view;
    CHECK(tb_symbol_prepared_view(prepared, &view) && view.identity == 1);
    before = account.used;
    TbSymbolPreparedFact_t *old = prepared;
    fail_at = allocation + 1;
    CHECK(tb_symbol_prepared_publish(owner, request, &prepared) == TB_SYMBOL_RESOURCE_FAILURE);
    fail_at = 0;
    CHECK(prepared == old && account.used == before && identities == 1);
    CHECK(tb_symbol_record_equal(&view.location.record, &request.location.record));

    RuntimeFixture_t runtime = {
        .current = {
            .generation = {
                .session = 11,
                .stop    = 22,
                .context = 33
            },
            .process           = 5,
            .instance          = 6,
            .instance_revision = 7,
            .mappings_revision = 8,
            .target_revision   = 9,
            .stopped           = true
        }
    };
    TbSymbolRuntimeBinding_t binding = {
        .capture           = plan.capture,
        .context           = runtime.current,
        .profile           = TB_SYMBOL_MAPPING_REVIEWED,
        .correspondence    = 41,
        .instance_evidence = 42,
        .mapping_evidence  = 43,
        .section           = 7,
        .artifact_begin    = 0x1000,
        .runtime_begin     = 0x8000,
        .bytes             = 0x100,
        .address_bytes     = 8
    };
    TbSymbolRuntimeLocation_t resolved;
    CHECK(tb_symbol_runtime_resolve(prepared, binding, runtime.current, 4, &resolved) == TB_SYMBOL_SUCCESS);
    CHECK(resolved.address == 0x8020 && resolved.bytes == 4);
    CHECK(tb_symbol_runtime_resolve(prepared, binding, runtime.current, 5, &resolved) == TB_SYMBOL_UNSUPPORTED);
    TbSymbolRuntimeBinding_t wrong = binding;
    wrong.section = 8;
    CHECK(tb_symbol_runtime_resolve(prepared, wrong, runtime.current, 4, &resolved) == TB_SYMBOL_UNSUPPORTED);
    wrong = binding;
    wrong.correspondence = 0;
    CHECK(tb_symbol_runtime_resolve(prepared, wrong, runtime.current, 4, &resolved) == TB_SYMBOL_UNSUPPORTED);
    wrong = binding;
    ++wrong.context.instance;
    CHECK(tb_symbol_runtime_resolve(prepared, wrong, runtime.current, 4, &resolved) == TB_SYMBOL_STALE);
    wrong = binding;
    wrong.runtime_begin = UINT64_MAX - 1;
    CHECK(tb_symbol_runtime_resolve(prepared, wrong, runtime.current, 4, &resolved) == TB_SYMBOL_UNSUPPORTED);

    TbSymbolRuntimeImages_t *images = tb_symbol_runtime_images_create(&fixture.frontend, &account,
        4, 4, &identities);
    CHECK(images);
    TbSymbolRuntimeImageRequest_t proof = {
        .capture            = plan.capture,
        .context            = runtime.current,
        .profile            = TB_SYMBOL_MAPPING_REVIEWED,
        .correspondence     = 41,
        .instance_evidence  = 42,
        .mapping_evidence   = 43,
        .matching_instances = 1,
        .sections           = &binding,
        .section_count      = 1
    };
    uint64_t receipt;
    CHECK(tb_symbol_runtime_image_publish(images, proof, &receipt) == TB_SYMBOL_SUCCESS);
    TbSymbolRuntimeBinding_t selected;
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt  = receipt,
        .section  = 7
    }, runtime.current, &selected) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_runtime_image_current(images, &selected, runtime.current));
    selected.profile = TB_SYMBOL_MAPPING_BACKEND;
    CHECK(!tb_symbol_runtime_image_current(images, &selected, runtime.current));
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt  = receipt,
        .section  = 8
    }, runtime.current, &selected) ==
          TB_SYMBOL_UNSUPPORTED);
    ++runtime.current.generation.stop;
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt  = receipt,
        .section  = 7
    }, runtime.current, &selected) == TB_SYMBOL_SUCCESS);
    CHECK(selected.context.generation.stop == runtime.current.generation.stop);
    --runtime.current.generation.stop;
    TbSymbolRuntimeBinding_t sections[] = {binding, binding};
    sections[1].section = 8;
    sections[1].artifact_begin = 0x2000;
    sections[1].runtime_begin = 0xa000;
    proof.sections = sections;
    proof.section_count = 2;
    CHECK(tb_symbol_runtime_image_publish(images, proof, &receipt) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt  = receipt,
        .section  = 8
    }, runtime.current, &selected) == TB_SYMBOL_SUCCESS);
    CHECK(selected.runtime_begin == 0xa000 && selected.artifact_begin == 0x2000);
    sections[1].runtime_begin = binding.runtime_begin;
    CHECK(tb_symbol_runtime_image_publish(images, proof, &receipt) == TB_SYMBOL_UNSUPPORTED);
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt  = receipt,
        .section  = 8
    }, runtime.current, &selected) == TB_SYMBOL_SUCCESS);
    proof.matching_instances = 2;
    CHECK(tb_symbol_runtime_image_publish(images, proof, &receipt) == TB_SYMBOL_UNSUPPORTED);
    CHECK(!tb_symbol_runtime_image_current(images, &binding, runtime.current));
    proof.matching_instances = 1;
    proof.sections = &binding;
    proof.section_count = 1;
    CHECK(tb_symbol_runtime_image_publish(images, proof, &receipt) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt = receipt,
        .section = 7
    }, runtime.current, &binding) == TB_SYMBOL_SUCCESS);

    TbSymbolRuntimeGuard_t *guard = tb_symbol_runtime_guard_create(&account, images, prepared, binding, 4,
        current_runtime, authorize_runtime, &runtime);
    CHECK(guard && !runtime.authorizations);
    CHECK(!tb_symbol_runtime_images_destroy(images));
    CHECK(!tb_symbol_runtime_guard_check(guard) && runtime.authorizations == 1);
    runtime.authorized = true;
    CHECK(tb_symbol_runtime_guard_check(guard) && runtime.authorizations == 2);
    ++runtime.current.mappings_revision;
    CHECK(!tb_symbol_runtime_guard_check(guard) && runtime.authorizations == 2);
    --runtime.current.mappings_revision;
    tb_symbol_runtime_image_withdraw(images, receipt);
    CHECK(!tb_symbol_runtime_guard_check(guard));
    TbSymbolRuntimeBinding_t replacement = binding;
    replacement.receipt = 0;
    proof.sections = &replacement;
    CHECK(tb_symbol_runtime_image_publish(images, proof, &receipt) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_runtime_image_binding(images, (TbSymbolRuntimeSelection_t) {
        .receipt = receipt,
        .section = 7
    }, runtime.current, &selected) == TB_SYMBOL_SUCCESS);
    CHECK(selected.receipt != binding.receipt && !tb_symbol_runtime_guard_check(guard));
    CHECK(runtime.authorizations == 2);
    CHECK(tb_symbol_evidence_withdraw(base));
    CHECK(!tb_symbol_evidence_current(support));
    CHECK(!tb_symbol_runtime_guard_check(guard) && !tb_symbol_prepared_view(prepared, &view));
    tb_symbol_runtime_guard_destroy(guard);
    CHECK(tb_symbol_runtime_images_destroy(images));
    tb_symbol_prepared_release(prepared);
    tb_symbol_evidence_release(support);
    tb_symbol_evidence_release(base);
    CHECK(tb_symbol_prepared_destroy(owner) && !account.used);
    finish(&fixture);
}


int main(void)
{
    prepared_runtime();
    fixed_membership();
    revisions_and_withdrawal();
    construction_changes();
    evidence_failures();
    allocation_failures();
    deep_dependencies();
    limits_and_budgets();
    cancellation_and_late_failure();
    puts("query scopes/evidence: membership, revisions, dependencies, failures and ownership passed");

    return 0;
}
