#define _POSIX_C_SOURCE 200809L
#include "model/breakpoints.h"
#include "model/code.h"
#include "../support/check.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    TbGdb_t                  *gdb;
    TbBreakpoints_t          *breakpoints;
    TbContext_t              *context;
    TbCode_t                 *code;
    TbSymbolPreparedFact_t   *source;
    TbSymbolPreparedFact_t   *disassembly;
    bool                      allow;
    TbSymbolBudget_t          frontend;
    TbSymbolBudget_t          evidence_budget;
    TbSymbolBudget_t          construction;
    TbSymbolBudget_t          prepared_budget;
    TbSymbolArtifactIds_t     artifact_ids;
    TbSymbolEvidenceIds_t     evidence_ids;
    TbSymbolArtifacts_t      *artifacts;
    TbSymbolEvidence_t       *evidence;
    TbSymbolPrepared_t       *prepared;
    TbSymbolPreparedFact_t   *selection[2];
    TbSymbolRuntimeImages_t  *images;
    TbSymbolArtifactCapture_t capture;
    uint64_t                  identities;
    uint64_t                  context_id;
    uint64_t                  content;
    uint64_t                  receipt;
    char                      path[64];
    char                      trace[64];
} Fixture_t;

static TbSymbolRuntimeContext_t stamp(Fixture_t *fixture)
{
    return (TbSymbolRuntimeContext_t) {
        .generation        = tb_gdb_generation(fixture->gdb),
        .process           = 11,
        .instance          = 12,
        .instance_revision = 1,
        .mappings_revision = 1,
        .target_revision   = 1,
        .stopped           = tb_gdb_state(fixture->gdb) == TB_GDB_STOPPED
    };
}


static bool current(void *user, const TbSymbolRuntimeBinding_t *binding, TbSymbolRuntimeContext_t *context)
{
    Fixture_t *fixture = user;
    (void)binding;
    *context = stamp(fixture);
    return true;
}


static bool prepare(void *user, const TbSymbolPreparedView_t *selection, TbNativeBreakProof_t *proof)
{
    Fixture_t *fixture = user;
    if (selection->location.record.content_id != fixture->content)
        return false;

    TbSymbolRuntimeContext_t now = stamp(fixture);
    TbSymbolRuntimeBinding_t binding;
    if (tb_symbol_runtime_image_binding(
            fixture->images, (TbSymbolRuntimeSelection_t) {
                .receipt = fixture->receipt,
                .section = 5
            }, now,
            &binding) != TB_SYMBOL_SUCCESS)
        return false;

    *proof = (TbNativeBreakProof_t) {
        .images           = fixture->images,
        .binding          = binding,
        .current          = now,
        .profile          = 19,
        .loader_qualified = true
    };
    return true;
}


static void emit(void *user, const TbGdbEvent_t *event)
{
    Fixture_t *fixture = user;
    (void)tb_break_event(fixture->breakpoints, event);
    if (fixture->code)
        (void)tb_code_event(fixture->code, event);
}


static void pump(Fixture_t *fixture)
{
    tb_gdb_pump(fixture->gdb, 1);
    tb_break_pump(fixture->breakpoints);
}


static void drain(Fixture_t *fixture)
{
    uint64_t deadline = tb_gdb_now_ms() + 4000;
    unsigned stable   = 0;
    while (stable < 8 && tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (!tb_gdb_pending(fixture->gdb) && !tb_break_busy(fixture->breakpoints))
            ++stable;
        else
            stable = 0;
    }
    if (stable != 8) {
        fprintf(stderr, "drain: pending=%zu busy=%d message=%s\n", tb_gdb_pending(fixture->gdb),
                tb_break_busy(fixture->breakpoints), tb_break_message(fixture->breakpoints));
        for (size_t i = 0; i < tb_break_native_count(fixture->breakpoints); ++i) {
            TbNativeBreakView_t view;
            CHECK(tb_break_native_view(fixture->breakpoints, i, &view));
            fprintf(stderr, "member %zu: state=%d id=%s reason=%s\n", i, view.state, view.backend,
                    view.reason);
        }
    }
    CHECK(stable == 8);
}


static void command(Fixture_t *fixture, const char *operation, const char *argument)
{
    const char *arguments[] = {argument};
    CHECK(tb_gdb_request(fixture->gdb, operation, arguments, argument ? 1 : 0, TB_GDB_SESSION, 999, 1000,
                         NULL));
    drain(fixture);
}


static size_t traffic(Fixture_t *fixture, const char *operation)
{
    FILE *file = fopen(fixture->trace, "r");
    CHECK(file);
    char  *line  = NULL;
    size_t bytes = 0;
    size_t count = 0;
    while (getline(&line, &bytes, file) >= 0) {
        if (strstr(line, operation))
            ++count;
    }
    free(line);
    CHECK(!fclose(file));
    return count;
}


static void selection(Fixture_t *fixture)
{
    CHECK(tb_symbol_budget_init(&fixture->frontend, 32 * 1024 * 1024));
    CHECK(tb_symbol_budget_reserve(&fixture->frontend, tb_code_storage_bytes() + tb_break_storage_bytes()));
    CHECK(tb_symbol_budget_init_child(&fixture->evidence_budget, 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&fixture->construction, 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&fixture->prepared_budget, 1024 * 1024, &fixture->frontend));
    fixture->artifacts = tb_symbol_artifacts_create(16, 128, &fixture->artifact_ids, &fixture->frontend);
    fixture->evidence  = tb_symbol_evidence_create(
        fixture->artifacts, &fixture->evidence_ids,
        (TbSymbolEvidenceBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence_budget,
            .construction = &fixture->construction
        },
        (TbSymbolEvidenceLimits_t) {
            .facts        = 16,
            .builds       = 4,
            .claims       = 16,
            .dependencies = 16
        });
    fixture->prepared =
        tb_symbol_prepared_create(&fixture->frontend, &fixture->prepared_budget, &fixture->identities);
    fixture->images = tb_symbol_runtime_images_create(&fixture->frontend, &fixture->prepared_budget, 4, 4,
                                                      &fixture->identities);
    CHECK(fixture->artifacts && fixture->evidence && fixture->prepared && fixture->images);
    (void)snprintf(fixture->path, sizeof(fixture->path), "/tmp/tb-native-break-XXXXXX");
    int descriptor = mkstemp(fixture->path);
    CHECK(descriptor >= 0 && write(descriptor, "abcd", 4) == 4 && fchmod(descriptor, 0400) == 0 &&
          close(descriptor) == 0);
    descriptor = open(fixture->path, O_RDONLY | O_CLOEXEC);
    struct stat info;
    CHECK(descriptor >= 0 && fstat(descriptor, &info) == 0);
    TbSymbolStorageKey_t key = {
        .device = (uint64_t)info.st_dev,
        .inode  = (uint64_t)info.st_ino
    };
    fixture->context_id = tb_symbol_artifact_prepare(fixture->artifacts, "authored code evidence fixture");
    CHECK(fixture->context_id);
    CHECK(tb_symbol_artifact_offer(fixture->artifacts, fixture->context_id,
                                   (TbSymbolAcquireOffer_t) {
                                       .bytes = 4,
                                       .key   = key
                                   }) == TB_SYMBOL_SUCCESS);
    TbSymbolAcquiredBytes_t bytes = {
        .bytes      = 4,
        .descriptor = descriptor,
        .key        = key
    };
    CHECK(tb_symbol_artifact_accept(fixture->artifacts, fixture->context_id, &bytes) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_artifact_publish(fixture->artifacts, fixture->context_id));
    TbSymbolArtifactLease_t *lease = tb_symbol_artifact_lease(fixture->artifacts, fixture->context_id);
    CHECK(lease && tb_symbol_artifact_lease_capture(lease, &fixture->capture));
    fixture->content = fixture->capture.content;
    tb_symbol_artifact_lease_release(lease);
    TbSymbolRecordId_t      record    = {
        .content_id    = fixture->content,
        .kind          = TB_SYMBOL_RECORD_DIE,
        .section_index = 2,
        .unit_offset   = 0,
        .record_offset = 1
    };
    TbSymbolEvidenceClaim_t claims[4] = {
        {
            .kind          = TB_SYMBOL_CLAIM_LOCATION,
            .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
            .record        = record,
            .section       = 2,
            .offset        = 1,
            .length        = 1,
            .section_bytes = 4,
            .selector      = TB_SYMBOL_PREPARE_CODE
        }
    };
    claims[1]                         = claims[0];
    claims[1].kind                    = TB_SYMBOL_CLAIM_DWARF_SOURCE;
    claims[2]                         = claims[0];
    claims[2].kind                    = TB_SYMBOL_CLAIM_COMPILED_LINE;
    claims[2].selector                = 1;
    claims[3]                         = claims[2];
    claims[3].selector                = 2;
    TbSymbolEvidencePlan_t   plan;
    TbSymbolEvidenceBuild_t *build = NULL;
    CHECK(tb_symbol_evidence_begin(
              fixture->evidence,
              (TbSymbolEvidenceRequest_t) {
                  .context            = fixture->context_id,
                  .request            = {
                      .request    = 1,
                      .consumer   = 1,
                      .revision   = fixture->capture.revision,
                      .generation = fixture->capture.content_revision
                  },
                  .process_generation = 1,
                  .claims             = claims,
                  .claim_count        = 4
              },
              &plan, &build) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    unsigned          steps = 0;
    do {
        outcome = tb_symbol_evidence_step(build, 256);
        CHECK(++steps < 100);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolEvidenceFact_t *support = NULL;
    CHECK(tb_symbol_evidence_finish(build, plan, outcome, &support) == TB_SYMBOL_SUCCESS);
    for (size_t i = 0; i < 2; ++i) {
        CHECK(tb_symbol_prepared_publish(
                  fixture->prepared,
                  (TbSymbolPreparedRequest_t) {
                      .location = {
                          .record            = record,
                          .kind              = TB_SYMBOL_PREPARE_CODE,
                          .section           = 5,
                          .address           = 0x2000 + i,
                          .source_record     = record,
                          .line              = 8,
                          .source_derivation = 9,
                          .source_row        = i + 1,
                          .path              = "/compiled/source.c"
                      },
                      .action   = TB_SYMBOL_PREPARE_BREAKPOINT,
                      .support  = support
                  },
                  &fixture->selection[i]) == TB_SYMBOL_SUCCESS);
    }
    CHECK(tb_symbol_prepared_publish(
              fixture->prepared,
              (TbSymbolPreparedRequest_t) {
                  .location = {
                      .record            = record,
                      .source_record     = record,
                      .kind              = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
                      .line              = 8,
                      .source_derivation = 9,
                      .path              = "/compiled/source.c"
                  },
                  .action   = TB_SYMBOL_PREPARE_SOURCE,
                  .support  = support
              },
              &fixture->source) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_prepared_publish(fixture->prepared,
                                     (TbSymbolPreparedRequest_t) {
                                         .location = {
                                             .record  = record,
                                             .kind    = TB_SYMBOL_PREPARE_CODE,
                                             .section = 5,
                                             .address = 0x2000
                                         },
                                         .action   = TB_SYMBOL_PREPARE_DISASSEMBLY,
                                         .support  = support
                                     },
                                     &fixture->disassembly) == TB_SYMBOL_SUCCESS);
    tb_symbol_evidence_release(support);
}


static void bind(Fixture_t *fixture)
{
    TbSymbolRuntimeContext_t now     = stamp(fixture);
    TbSymbolRuntimeBinding_t section = {
        .capture           = fixture->capture,
        .context           = now,
        .profile           = TB_SYMBOL_MAPPING_BACKEND,
        .correspondence    = 16,
        .instance_evidence = 17,
        .mapping_evidence  = 18,
        .section           = 5,
        .artifact_begin    = 0x2000,
        .runtime_begin     = 0x1000,
        .bytes             = 16,
        .address_bytes     = 8
    };
    CHECK(
        tb_symbol_runtime_image_publish(fixture->images,
                                        (TbSymbolRuntimeImageRequest_t) {
                                            .capture            = fixture->capture,
                                            .context            = now,
                                            .profile            = TB_SYMBOL_MAPPING_BACKEND,
                                            .correspondence     = 16,
                                            .instance_evidence  = 17,
                                            .mapping_evidence   = 18,
                                            .matching_instances = 1,
                                            .sections           = &section,
                                            .section_count      = 1
                                        },
                                        &fixture->receipt) == TB_SYMBOL_SUCCESS);
}


static void start(Fixture_t *fixture, const char *tool)
{
    memset(fixture, 0, sizeof(*fixture));
    CHECK(setenv("TB_FAKE_MODE", "se15", 1) == 0);
    (void)snprintf(fixture->trace, sizeof(fixture->trace), "/tmp/tb-native-break-trace-XXXXXX");
    int descriptor = mkstemp(fixture->trace);
    CHECK(descriptor >= 0 && close(descriptor) == 0 && unlink(fixture->trace) == 0);
    CHECK(setenv("TB_FAKE_TRACE", fixture->trace, 1) == 0);
    fixture->gdb         = tb_gdb_create(emit, fixture);
    fixture->breakpoints = tb_break_create(fixture->gdb);
    fixture->context     = tb_context_create(fixture->gdb);
    fixture->code        = tb_code_create(fixture->gdb, fixture->context);
    CHECK(fixture->context && fixture->code);
    CHECK(fixture->gdb && fixture->breakpoints && tb_gdb_start(fixture->gdb, tool, 1000));
    uint64_t deadline = tb_gdb_now_ms() + 2000;
    while (tb_gdb_state(fixture->gdb) == TB_GDB_STARTING && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(tb_gdb_state(fixture->gdb) == TB_GDB_READY);
    tb_gdb_guard_configured(fixture->gdb);
    command(fixture, "-native-stop", NULL);
    CHECK(tb_gdb_state(fixture->gdb) == TB_GDB_STOPPED);
    selection(fixture);
    bind(fixture);
}


static void finish(Fixture_t *fixture)
{
    tb_gdb_close(fixture->gdb);
    uint64_t deadline = tb_gdb_now_ms() + 3000;
    while (tb_gdb_state(fixture->gdb) != TB_GDB_DISCONNECTED && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(tb_gdb_state(fixture->gdb) == TB_GDB_DISCONNECTED);
    tb_break_destroy(fixture->breakpoints);
    tb_code_destroy(fixture->code);
    tb_context_destroy(fixture->context);
    CHECK(tb_symbol_budget_release(&fixture->frontend, tb_code_storage_bytes() + tb_break_storage_bytes()));
    CHECK(tb_gdb_destroy(fixture->gdb));
    for (size_t i = 0; i < 2; ++i)
        tb_symbol_prepared_release(fixture->selection[i]);
    tb_symbol_prepared_release(fixture->source);
    tb_symbol_prepared_release(fixture->disassembly);
    CHECK(tb_symbol_runtime_images_destroy(fixture->images));
    CHECK(tb_symbol_prepared_destroy(fixture->prepared));
    unsigned collected = 0;
    while (tb_symbol_evidence_collect(fixture->evidence))
        CHECK(++collected < 10000);
    CHECK(tb_symbol_evidence_destroy(fixture->evidence));
    CHECK(tb_symbol_artifact_close(fixture->artifacts, fixture->context_id));
    TbSymbolArtifactCleanup_t cleanup;
    CHECK(tb_symbol_artifact_evict(fixture->artifacts, fixture->content, &cleanup));
    CHECK(unlink(fixture->path) == 0 && tb_symbol_artifact_backing_cleaned(fixture->artifacts, cleanup));
    CHECK(tb_symbol_artifacts_destroy(fixture->artifacts));
    CHECK(!fixture->frontend.used);
    CHECK(unlink(fixture->trace) == 0);
    CHECK(unsetenv("TB_FAKE_MODE") == 0 && unsetenv("TB_FAKE_TRACE") == 0);
}


static bool compiled_source(void *user, const TbSymbolPreparedView_t *source, uint64_t line,
                            TbSymbolPreparedFact_t **facts, size_t capacity, size_t *count,
                            uint64_t *proposed)
{
    Fixture_t *fixture = user;
    if (!line || capacity < 2 || strcmp(source->location.path, "/compiled/source.c") != 0)
        return false;

    facts[0]  = fixture->selection[0];
    facts[1]  = fixture->selection[1];
    *count    = 2;
    *proposed = 8;
    return true;
}


static void adapter(Fixture_t *fixture)
{
    tb_break_native_adapter(fixture->breakpoints, (TbNativeBreakAdapter_t) {
        .prepare = prepare,
        .source  = compiled_source,
        .current = current,
        .context = fixture
    });
}


static uint64_t install(Fixture_t *fixture)
{
    uint64_t set = 0;
    CHECK(tb_break_native_add(fixture->breakpoints,
                              (TbNativeBreakRequest_t) {
                                  .facts  = fixture->selection,
                                  .count  = 2,
                                  .ignore = 3
                              },
                              &set));
    drain(fixture);
    for (size_t i = 0; i < 2; ++i) {
        TbNativeBreakView_t view;
        CHECK(tb_break_native_view(fixture->breakpoints, i, &view));
        CHECK(view.set == set && view.state == TB_NATIVE_BREAK_INSTALLED && view.ignore == 3);
        CHECK(view.address == 0x1000 + i && *view.backend);
    }
    return set;
}


static void lifecycle(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    uint64_t inert;
    CHECK(tb_break_native_add(fixture.breakpoints,
                              (TbNativeBreakRequest_t) {
                                  .facts = fixture.selection,
                                  .count = 1
                              }, &inert));
    TbNativeBreakView_t view;
    CHECK(tb_break_native_view(fixture.breakpoints, 0, &view) && view.state == TB_NATIVE_BREAK_UNAVAILABLE);
    CHECK(!traffic(&fixture, "-break-insert") && tb_break_native_forget(fixture.breakpoints, inert));
    adapter(&fixture);
    uint64_t set = install(&fixture);
    CHECK(tb_break_native_omissions(fixture.breakpoints) == 2);
    CHECK(tb_break_native_view(fixture.breakpoints, 0, &view));
    CHECK(tb_break_ignore(fixture.breakpoints, view.backend, "7"));
    drain(&fixture);
    CHECK(tb_break_native_view(fixture.breakpoints, 0, &view) && view.ignore == 7 &&
          view.state == TB_NATIVE_BREAK_INSTALLED);
    TbBreakDefinition_t imported;
    CHECK(!tb_break_importable(fixture.breakpoints, view.backend, &imported));
    CHECK(!tb_break_condition(fixture.breakpoints, view.backend, "1"));
    CHECK(tb_gdb_console_review(fixture.gdb, "echo reviewed"));
    tb_gdb_console_cancel(fixture.gdb);
    CHECK(tb_gdb_guard_state(fixture.gdb) == TB_GDB_GUARD_QUALIFIED);
    CHECK(!traffic(&fixture, "-break-delete"));
    CHECK(tb_gdb_console_review(fixture.gdb, "echo reviewed"));
    TbGdbConsoleView_t review = tb_gdb_console_view(fixture.gdb);
    CHECK(review.inventory.installed == 2 && tb_gdb_console_approve(fixture.gdb, review.identity));
    CHECK(!tb_gdb_request(fixture.gdb, "-exec-continue", NULL, 0, TB_GDB_SESSION, 100, 1000, NULL));
    drain(&fixture);
    tb_gdb_console_advance(fixture.gdb);
    review = tb_gdb_console_view(fixture.gdb);
    CHECK(review.state == TB_GDB_CONSOLE_AUTHORIZED && !review.inventory.installed);
    CHECK(traffic(&fixture, "-break-delete") == 2 && !traffic(&fixture, "-break-delete 900"));
    CHECK(tb_gdb_console_send(fixture.gdb, review.identity, 1234, 1000, NULL));
    drain(&fixture);
    CHECK(tb_gdb_guard_state(fixture.gdb) == TB_GDB_GUARD_DISQUALIFIED);
    CHECK(tb_break_native_view(fixture.breakpoints, 0, &view) && view.state == TB_NATIVE_BREAK_RETIRED);
    CHECK(tb_break_native_forget(fixture.breakpoints, set));
    CHECK(tb_gdb_console_review(fixture.gdb, "echo second"));
    review = tb_gdb_console_view(fixture.gdb);
    CHECK(tb_gdb_console_approve(fixture.gdb, review.identity));
    CHECK(tb_gdb_console_send(fixture.gdb, review.identity, 1235, 1000, NULL));
    drain(&fixture);
    finish(&fixture);
}


static void withdrawn(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    uint64_t set = install(&fixture);
    tb_symbol_runtime_image_withdraw(fixture.images, fixture.receipt);
    CHECK(!tb_gdb_request(fixture.gdb, "-exec-continue", NULL, 0, TB_GDB_SESSION, 100, 1000, NULL));
    drain(&fixture);
    CHECK(traffic(&fixture, "-break-delete") == 2);
    CHECK(tb_break_native_forget(fixture.breakpoints, set));
    finish(&fixture);
}


static void retirement_failure(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    (void)install(&fixture);
    command(&fixture, "-native-case", "1");
    CHECK(tb_gdb_console_review(fixture.gdb, "echo blocked"));
    TbGdbConsoleView_t review = tb_gdb_console_view(fixture.gdb);
    CHECK(tb_gdb_console_approve(fixture.gdb, review.identity));
    uint64_t deadline = tb_gdb_now_ms() + 2000;
    while (!tb_gdb_console_view(fixture.gdb).inventory.uncertain && tb_gdb_now_ms() < deadline)
        pump(&fixture);
    tb_gdb_console_advance(fixture.gdb);
    review = tb_gdb_console_view(fixture.gdb);
    CHECK(review.state == TB_GDB_CONSOLE_FAILED && review.inventory.uncertain);
    CHECK(!tb_gdb_console_send(fixture.gdb, review.identity, 1234, 1000, NULL));
    CHECK(!traffic(&fixture, "echo blocked") && !traffic(&fixture, "-break-delete 900"));
    finish(&fixture);
}


static void source_actions(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    uint64_t set      = 0;
    uint64_t proposed = 0;
    TbNativeSourceRequest_t request = {
        .source = fixture.source,
        .line   = 7
    };
    CHECK(!tb_break_native_source(fixture.breakpoints, request, &set, &proposed));
    CHECK(proposed == 8 && !traffic(&fixture, "-break-insert"));
    request.confirmed_line = 8;
    CHECK(tb_break_native_source(fixture.breakpoints, request, &set, &proposed));
    drain(&fixture);
    CHECK(tb_break_native_source_find(fixture.breakpoints, fixture.source, 8) == set);
    CHECK(!tb_break_native_source_find(fixture.breakpoints, fixture.source, 7));
    CHECK(tb_break_native_retire(fixture.breakpoints, set));
    drain(&fixture);
    CHECK(tb_break_native_forget(fixture.breakpoints, set));
    finish(&fixture);
}


static bool code_authorize(void *user, const TbSymbolRuntimeLocation_t *location)
{
    Fixture_t *fixture = user;
    return fixture->allow && location->address == 0x1000 && location->bytes == 16;
}


static void code_actions(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    TbNativeBreakProof_t   proof;
    TbSymbolPreparedView_t selected;
    CHECK(tb_symbol_prepared_view(fixture.disassembly, &selected) && prepare(&fixture, &selected, &proof));
    TbNativeCodeRequest_t request = {
        .fact      = fixture.disassembly,
        .images    = fixture.images,
        .binding   = proof.binding,
        .current   = current,
        .authorize = code_authorize,
        .context   = &fixture
    };
    CHECK(!tb_code_native_address(fixture.code, 0, request));
    CHECK(!traffic(&fixture, "-data-disassemble"));
    fixture.allow = true;
    CHECK(tb_code_native_address(fixture.code, 0, request));
    drain(&fixture);
    CHECK(tb_code_view(fixture.code, 0)->instruction_count == 2);
    CHECK(traffic(&fixture, "-data-disassemble") == 1 && !traffic(&fixture, "-data-evaluate-expression"));
    CHECK(tb_code_native_view(fixture.code, 0));
    CHECK(!tb_code_assembly_page(fixture.code, 0, 1));

    for (unsigned fault = 5; fault <= 6; ++fault) {
        command(&fixture, "-native-case", fault == 5 ? "5" : "6");
        CHECK(tb_code_native_address(fixture.code, 0, request));
        drain(&fixture);
        const TbCodeView_t *view = tb_code_view(fixture.code, 0);
        CHECK(view->instruction_count == 2 && view->instructions[0].numeric == 0x1000);
        CHECK(strstr(view->assembly_error, "malformed"));
    }
    command(&fixture, "-native-case", "0");
    CHECK(tb_code_native_address(fixture.code, 0, request));
    tb_symbol_runtime_image_withdraw(fixture.images, fixture.receipt);
    drain(&fixture);
    CHECK(tb_code_view(fixture.code, 0)->instruction_count == 2 && tb_code_view(fixture.code, 0)->stale);
    CHECK(traffic(&fixture, "-data-disassemble") == 3);
    finish(&fixture);
}


static void pending_fence(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    uint64_t set = 0;
    CHECK(tb_break_native_add(fixture.breakpoints,
                              (TbNativeBreakRequest_t) {
                                  .facts = fixture.selection,
                                  .count = 2
                              }, &set));
    tb_break_pump(fixture.breakpoints);
    CHECK(tb_gdb_pending(fixture.gdb));
    CHECK(tb_gdb_console_review(fixture.gdb, "echo fenced"));
    TbGdbConsoleView_t review = tb_gdb_console_view(fixture.gdb);
    CHECK(review.inventory.pending == 2 && tb_gdb_console_approve(fixture.gdb, review.identity));
    drain(&fixture);
    tb_gdb_console_advance(fixture.gdb);
    review = tb_gdb_console_view(fixture.gdb);
    CHECK(review.state == TB_GDB_CONSOLE_AUTHORIZED && !review.inventory.uncertain);
    CHECK(!traffic(&fixture, "-break-insert"));
    tb_gdb_console_cancel(fixture.gdb);
    CHECK(tb_gdb_guard_state(fixture.gdb) == TB_GDB_GUARD_DISQUALIFIED);
    CHECK(tb_break_native_forget(fixture.breakpoints, set));
    finish(&fixture);
}


static void running_and_cancel(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    uint64_t set = install(&fixture);
    CHECK(tb_gdb_console_review(fixture.gdb, "echo running"));
    command(&fixture, "-exec-continue", NULL);
    CHECK(tb_gdb_state(fixture.gdb) == TB_GDB_RUNNING);
    TbGdbConsoleView_t review = tb_gdb_console_view(fixture.gdb);
    CHECK(!tb_gdb_console_approve(fixture.gdb, review.identity));
    CHECK(!review.inventory.fenced && !traffic(&fixture, "-break-delete"));
    command(&fixture, "-native-stop", NULL);
    review = tb_gdb_console_view(fixture.gdb);
    CHECK(review.state == TB_GDB_CONSOLE_STALE);
    CHECK(tb_gdb_console_review(fixture.gdb, "echo running"));
    review = tb_gdb_console_view(fixture.gdb);
    CHECK(tb_gdb_console_approve(fixture.gdb, review.identity));
    tb_gdb_console_cancel(fixture.gdb);
    drain(&fixture);
    CHECK(tb_gdb_guard_state(fixture.gdb) == TB_GDB_GUARD_SUSPENDED);
    CHECK(traffic(&fixture, "-break-delete") == 2 && !traffic(&fixture, "echo running"));
    CHECK(tb_break_native_reconcile(fixture.breakpoints));
    CHECK(tb_gdb_guard_state(fixture.gdb) == TB_GDB_GUARD_QUALIFIED);
    CHECK(tb_break_native_forget(fixture.breakpoints, set));
    finish(&fixture);
}


static void run_to(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    uint64_t set;
    CHECK(tb_break_native_add(
        fixture.breakpoints,
        (TbNativeBreakRequest_t) {
            .facts  = fixture.selection,
            .count  = 2,
            .thread = "7",
            .run_to = true
        },
        &set));
    drain(&fixture);
    CHECK(tb_gdb_state(fixture.gdb) == TB_GDB_RUNNING && !tb_break_native_omissions(fixture.breakpoints));
    CHECK(traffic(&fixture, "-exec-continue --thread 7") == 1);
    command(&fixture, "-native-stop", NULL);
    CHECK(traffic(&fixture, "-break-delete") == 2 && !traffic(&fixture, "-break-delete 900"));
    CHECK(tb_break_native_forget(fixture.breakpoints, set));
    finish(&fixture);
}


static void resource_failure(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    size_t used                   = fixture.prepared_budget.used;
    size_t limit                  = fixture.prepared_budget.limit;
    fixture.prepared_budget.limit = used;
    uint64_t set                  = 0;
    CHECK(!tb_break_native_add(fixture.breakpoints,
                               (TbNativeBreakRequest_t) {
                                   .facts = fixture.selection,
                                   .count = 2
                               }, &set));
    CHECK(!tb_break_native_count(fixture.breakpoints) && fixture.prepared_budget.used == used);
    fixture.prepared_budget.limit = limit;
    finish(&fixture);
}


static void ownership_failure(const char *tool, const char *fault)
{
    Fixture_t fixture;
    start(&fixture, tool);
    adapter(&fixture);
    command(&fixture, "-native-case", fault);
    uint64_t set;
    CHECK(tb_break_native_add(fixture.breakpoints,
                              (TbNativeBreakRequest_t) {
                                  .facts = fixture.selection,
                                  .count = 1
                              }, &set));
    uint64_t deadline = tb_gdb_now_ms() + 2000;
    while (!tb_gdb_console_view(fixture.gdb).inventory.uncertain && tb_gdb_now_ms() < deadline)
        pump(&fixture);
    CHECK(tb_gdb_console_view(fixture.gdb).inventory.uncertain);
    CHECK(!traffic(&fixture, "-break-enable") && !traffic(&fixture, "-break-delete"));
    CHECK(!tb_break_native_forget(fixture.breakpoints, set));
    CHECK(!tb_gdb_request(fixture.gdb, "-exec-continue", NULL, 0, TB_GDB_SESSION, 100, 1000, NULL));
    finish(&fixture);
}


int main(int argc, char *argv[])
{
    CHECK(argc == 2);
    lifecycle(argv[1]);
    withdrawn(argv[1]);
    retirement_failure(argv[1]);
    source_actions(argv[1]);
    code_actions(argv[1]);
    pending_fence(argv[1]);
    running_and_cancel(argv[1]);
    run_to(argv[1]);
    resource_failure(argv[1]);
    ownership_failure(argv[1], "2");
    ownership_failure(argv[1], "3");
    ownership_failure(argv[1], "4");
    puts(
        "PASS exact managed native sets, zero-operation transfer, guarded retirement and unrelated ownership");
    return EXIT_SUCCESS;
}
