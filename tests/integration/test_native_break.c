#define _POSIX_C_SOURCE 200809L
#include "model/breakpoints.h"
#include "model/code.h"
#include "tui/setup_capture.h"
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
    TbSymbolPreparedFact_t   *watch;
    TbSymbolPreparedFact_t   *memory;
    bool                      allow;
    unsigned                  source_case;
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
    TbSymbolEvidenceClaim_t claims[6] = {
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
    claims[4]                         = claims[0];
    claims[4].selector                = TB_SYMBOL_PREPARE_DATA;
    claims[5]                         = claims[0];
    claims[5].kind                    = TB_SYMBOL_CLAIM_SCALAR;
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
                  .claim_count        = 6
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
    TbSymbolScalarSchema_t scalar = {
        .kind       = TB_SYMBOL_SCALAR_UNSIGNED,
        .byte_order = TB_SYMBOL_LITTLE_ENDIAN,
        .bytes      = 4
    };
    CHECK(tb_symbol_prepared_publish(fixture->prepared, (TbSymbolPreparedRequest_t) {
        .location = {
            .record  = record,
            .kind    = TB_SYMBOL_PREPARE_DATA,
            .section = 5,
            .address = 0x2000,
            .bytes   = 4
        },
        .action  = TB_SYMBOL_PREPARE_WATCH,
        .support = support,
        .scalar  = &scalar
    }, &fixture->watch) == TB_SYMBOL_SUCCESS);
    fixture->memory = tb_symbol_prepared_memory(fixture->watch);
    CHECK(fixture->memory);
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
    tb_symbol_prepared_release(fixture->watch);
    tb_symbol_prepared_release(fixture->memory);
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
    *count    = fixture->source_case == 1 ? 1 : 2;
    *proposed = fixture->source_case == 2 ? 9 : 8;
    if (fixture->source_case == 3)
        facts[1] = facts[0];
    if (fixture->source_case == 4) {
        if (capacity < 3)
            return false;
        facts[2] = facts[0];
        *count = 3;
    }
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
    CHECK(!tb_break_native_source_find(fixture.breakpoints, fixture.source, 7));
    CHECK(!tb_break_native_source_find(fixture.breakpoints, fixture.source, 8));
    request.confirmed_line = 8;
    CHECK(tb_break_native_source(fixture.breakpoints, request, &set, &proposed));
    drain(&fixture);
    CHECK(tb_break_native_source_find(fixture.breakpoints, fixture.source, 8) == set);
    CHECK(tb_break_native_source_find(fixture.breakpoints, fixture.source, 7) == set);
    CHECK(!tb_break_native_source_find(fixture.breakpoints, fixture.source, 6));
    CHECK(!tb_break_native_source_find(fixture.breakpoints, fixture.source, 9));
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


static void unread_persistence(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    CHECK(tb_symbol_budget_reserve(&fixture.frontend, tb_variables_storage_bytes()));
    TbSymbolPreparedView_t selected;
    CHECK(tb_symbol_prepared_view(fixture.watch, &selected));
    TbSymbolEvidenceFact_t *support = tb_symbol_prepared_support(fixture.watch);
    TbSymbolPreparedFact_t *untyped = NULL;
    CHECK(support && tb_symbol_prepared_publish(fixture.prepared, (TbSymbolPreparedRequest_t) {
        .location = selected.location,
        .action   = TB_SYMBOL_PREPARE_WATCH,
        .support  = support
    }, &untyped) == TB_SYMBOL_SUCCESS);
    tb_symbol_evidence_release(support);
    TbVariables_t *variables = tb_variables_create(fixture.gdb, fixture.context);
    uint64_t identity = 0;
    CHECK(variables && tb_variables_native_restore(variables, untyped, "Unsupported scalar intent",
                                                   TB_VARIABLE_HEX, &identity));
    TbWatchDefinition_t definition;
    CHECK(tb_variables_definition(variables, 0, &definition) && definition.identity == identity);
    CHECK(definition.kind == TB_WATCH_NATIVE && definition.format == TB_VARIABLE_HEX);
    CHECK(!tb_variables_row(variables, TB_VARIABLE_WATCHES, 0)->fresh);
    CHECK(!tb_variables_read(variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(!traffic(&fixture, "-var-create") && !traffic(&fixture, "-data-read-memory") &&
          !traffic(&fixture, "-data-evaluate-expression"));
    tb_variables_destroy(variables);
    tb_symbol_prepared_release(untyped);
    CHECK(tb_symbol_budget_release(&fixture.frontend, tb_variables_storage_bytes()));
    finish(&fixture);
}


static bool saved_source(void *user, int pane, TbSymbolPreparedFact_t **fact, char local_path[TB_SETUP_PATH])
{
    Fixture_t *fixture = user;
    *fact = NULL;
    if (pane != 0)
        return false;
    CHECK(tb_symbol_prepared_retain(fixture->source));
    *fact = fixture->source;
    memcpy(local_path, "/mapped/source.c", sizeof("/mapped/source.c"));
    return true;
}


static void persistence(const char *tool)
{
    Fixture_t fixture;
    start(&fixture, tool);
    fixture.frontend.limit = 128 * 1024 * 1024;
    size_t charge = tb_setup_capture_native_storage_bytes() + 2 * tb_memory_storage_bytes() +
                    2 * tb_variables_storage_bytes();
    CHECK(tb_symbol_budget_reserve(&fixture.frontend, charge));
    TbMemory_t *memory = tb_memory_create(fixture.gdb, fixture.context);
    TbMemory_t *restored_memory = tb_memory_create(fixture.gdb, fixture.context);
    TbVariables_t *variables = tb_variables_create(fixture.gdb, fixture.context);
    TbVariables_t *restored_variables = tb_variables_create(fixture.gdb, fixture.context);
    CHECK(memory && restored_memory && variables && restored_variables);
    uint64_t watch = 0;
    CHECK(tb_variables_native_restore(variables, fixture.watch, "same name", TB_VARIABLE_HEX, &watch));
    CHECK(tb_memory_draft_native(memory, 3, fixture.memory, "same name"));
    unsigned ignores[] = {3, 7};
    uint64_t original = 0;
    CHECK(tb_break_native_add(fixture.breakpoints, (TbNativeBreakRequest_t) {
        .source        = fixture.source,
        .facts         = fixture.selection,
        .count         = 2,
        .ignore_counts = ignores
    }, &original));
    CHECK(!traffic(&fixture, "-break-insert"));
    uint64_t temporary = 0;
    CHECK(tb_break_native_add(fixture.breakpoints, (TbNativeBreakRequest_t) {
        .facts  = fixture.selection,
        .count  = 1,
        .thread = "7",
        .run_to = true
    }, &temporary));
    TbLayout_t layout;
    TbDemo_t workspace;
    tb_layout_init(&layout);
    tb_demo_init(&workspace);
    const char *expressions[TB_MAX_PANES];
    for (size_t i = 0; i < TB_MAX_PANES; ++i)
        expressions[i] = "";
    TbSetupCapture_t *capture = tb_setup_capture_create(NULL);
    CHECK(capture && tb_setup_capture_update(capture, &layout, &workspace, fixture.code, memory,
                                             variables, fixture.breakpoints, expressions));
    CHECK(tb_setup_capture_symbols(capture, (TbSetupNativeCapture_t) {
        .artifacts   = fixture.artifacts,
        .memory      = memory,
        .variables   = variables,
        .breakpoints = fixture.breakpoints,
        .source      = saved_source,
        .context     = &fixture
    }));
    CHECK(tb_setup_capture_native_count(capture) == 6);
    json_object *encoded = tb_setup_encode(tb_setup_capture_current(capture));
    CHECK(encoded);
    TbSetup_t *decoded = tb_setup_decode(encoded);
    CHECK(decoded && decoded->native_count == 6 && !decoded->watch_count);
    CHECK(!*decoded->panes[3].memory_expression);
    json_object_put(encoded);
    size_t capacity_charge = 4 * (sizeof(decoded->native) + sizeof(decoded->native_count));
    CHECK(tb_symbol_budget_reserve(&fixture.frontend, capacity_charge));
    TbSetup_t *full = malloc(sizeof(*full));
    CHECK(full);
    *full = *decoded;
    TbSetupNative_t watch_template = {0};
    for (size_t i = 0; i < decoded->native_count; ++i) {
        if (decoded->native[i].kind == TB_SETUP_NATIVE_WATCH)
            watch_template = decoded->native[i];
    }
    CHECK(watch_template.id);
    full->native_count = TB_SETUP_NATIVE;
    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
        full->native[i] = watch_template;
        full->native[i].id = full->next_id++;
    }
    TbSetupCapture_t *saturated = tb_setup_capture_create(full);
    CHECK(saturated && tb_setup_capture_restore(saturated, full, &layout, &workspace, fixture.code,
                                                 restored_memory, restored_variables));
    CHECK(tb_setup_capture_update(saturated, &layout, &workspace, fixture.code, memory,
                                    variables, fixture.breakpoints, expressions));
    CHECK(!tb_setup_capture_symbols(saturated, (TbSetupNativeCapture_t) {
        .artifacts   = fixture.artifacts,
        .memory      = memory,
        .variables   = variables,
        .breakpoints = fixture.breakpoints
    }));
    CHECK(strstr(tb_setup_capture_native_error(saturated), "capacity"));
    CHECK(tb_setup_capture_native_count(saturated) == TB_SETUP_NATIVE);
    CHECK(tb_setup_capture_native_entry(saturated, 0)->id == full->native[0].id);
    tb_setup_capture_destroy(saturated);
    free(full);
    CHECK(tb_symbol_budget_release(&fixture.frontend, capacity_charge));
    TbSetupCapture_t *restored = tb_setup_capture_create(decoded);
    CHECK(restored && tb_setup_capture_restore(restored, decoded, &layout, &workspace, fixture.code,
                                               restored_memory, restored_variables));
    CHECK(!tb_variables_definitions(restored_variables));
    TbMemoryDraft_t draft;
    CHECK(tb_memory_draft(restored_memory, 3, &draft) && draft.kind != TB_MEMORY_DRAFT_NATIVE);
    uint64_t group = 0;
    uint64_t watch_id = 0;
    for (size_t i = 0; i < tb_setup_capture_native_count(restored); ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(restored, i);
        CHECK(!tb_setup_capture_native_fact(restored, entry->id));
        TbSymbolPreparedFact_t *fact = entry->kind == TB_SETUP_NATIVE_WATCH ? fixture.watch
            : entry->kind == TB_SETUP_NATIVE_MEMORY ? fixture.memory
            : entry->kind == TB_SETUP_NATIVE_SOURCE ? fixture.source
            : fixture.selection[entry->location.row == 2 ? 1 : 0];
        TbSetupNative_t changed = *entry;
        changed.digest[0] = changed.digest[0] == 'b' ? 'c' : 'b';
        CHECK(!tb_setup_native_matches(&changed, fixture.artifacts, fact));
        CHECK(!tb_setup_capture_native_associate(restored, &changed, fixture.artifacts, fact));
        CHECK(tb_setup_capture_native_associate(restored, entry, fixture.artifacts, fact));
        if (entry->kind == TB_SETUP_NATIVE_WATCH)
            watch_id = entry->id;
        if (entry->kind == TB_SETUP_NATIVE_BREAKPOINT)
            group = entry->group;
    }
    CHECK(watch_id && group && !traffic(&fixture, "-break-insert"));
    for (size_t i = 0; i < tb_setup_capture_native_count(restored); ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(restored, i);
        if (entry->kind != TB_SETUP_NATIVE_WATCH && entry->kind != TB_SETUP_NATIVE_MEMORY)
            continue;
        TbSymbolPreparedFact_t *fact = tb_setup_capture_native_fact(restored, entry->id);
        CHECK(fact && tb_setup_capture_native_ready(restored, entry->id, fixture.artifacts));
        uint64_t model = entry->pane;
        if (entry->kind == TB_SETUP_NATIVE_WATCH) {
            CHECK(tb_variables_native_restore(restored_variables, fact, entry->label,
                                               (TbVariableFormat_e)entry->format, &model));
            TbWatchDefinition_t definition;
            CHECK(tb_variables_definition(restored_variables, 0, &definition));
            CHECK(definition.kind == TB_WATCH_NATIVE && definition.format == TB_VARIABLE_HEX);
            CHECK(!tb_variables_row(restored_variables, TB_VARIABLE_WATCHES, 0)->fresh);
        } else {
            CHECK(tb_memory_draft_native(restored_memory, 3, fact, entry->label));
            CHECK(tb_memory_draft(restored_memory, 3, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE);
        }
        CHECK(tb_setup_capture_native_adopt(restored, (TbSetupNativeAdoption_t) {
            .saved = entry->id,
            .model = model
        }));
        CHECK(!tb_setup_capture_native_ready(restored, entry->id, fixture.artifacts));
        tb_symbol_prepared_release(fact);
    }
    CHECK(!traffic(&fixture, "-var-create") && !traffic(&fixture, "-data-read-memory") &&
          !traffic(&fixture, "-data-evaluate-expression"));
    adapter(&fixture);
    CHECK(!traffic(&fixture, "-break-insert"));
    const TbSetupNative_t *member = NULL;
    for (size_t i = 0; i < tb_setup_capture_native_count(restored); ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(restored, i);
        if (entry->id == group)
            member = entry;
    }
    CHECK(member);
    tb_setup_capture_native_clear(restored);
    const TbSetupNative_t *origin = NULL;
    for (size_t i = 0; i < tb_setup_capture_native_count(restored); ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(restored, i);
        if (entry->group == member->group && entry->kind == TB_SETUP_NATIVE_SOURCE)
            origin = entry;
    }
    CHECK(origin && tb_setup_capture_native_associate(restored, origin, fixture.artifacts, fixture.source));
    for (unsigned scenario = 1; scenario <= 4; ++scenario) {
        fixture.source_case = scenario;
        CHECK(!tb_setup_capture_native_match_set(restored, member, fixture.artifacts, fixture.breakpoints));
        CHECK(!tb_setup_capture_native_fact(restored, member->id));
        CHECK(!traffic(&fixture, "-break-insert"));
    }
    fixture.source_case = 0;
    CHECK(tb_setup_capture_native_match_set(restored, member, fixture.artifacts, fixture.breakpoints));
    CHECK(tb_setup_capture_native_ready(restored, member->id, fixture.artifacts));
    TbSymbolPreparedFact_t *before = tb_setup_capture_native_fact(restored, member->id);
    fixture.source_case = 3;
    CHECK(!tb_setup_capture_native_match_set(restored, member, fixture.artifacts, fixture.breakpoints));
    TbSymbolPreparedFact_t *after = tb_setup_capture_native_fact(restored, member->id);
    CHECK(before && after == before);
    tb_symbol_prepared_release(before);
    tb_symbol_prepared_release(after);
    fixture.source_case = 1;
    CHECK(!tb_setup_capture_native_install(restored, member, fixture.artifacts, fixture.breakpoints));
    CHECK(!traffic(&fixture, "-break-insert"));
    fixture.source_case = 0;
    CHECK(tb_setup_capture_native_install(restored, member, fixture.artifacts, fixture.breakpoints));
    CHECK(!tb_setup_capture_native_install(restored, member, fixture.artifacts, fixture.breakpoints));
    drain(&fixture);
    CHECK(traffic(&fixture, "-break-insert") == 2);
    uint64_t installed = 0;
    size_t matched = 0;
    for (size_t i = 0; i < tb_break_native_count(fixture.breakpoints); ++i) {
        TbNativeBreakView_t view;
        CHECK(tb_break_native_view(fixture.breakpoints, i, &view));
        if (view.set != original && view.set != temporary) {
            installed = view.set;
            CHECK(view.state == TB_NATIVE_BREAK_INSTALLED && view.ignore == ignores[matched]);
            ++matched;
        }
    }
    CHECK(matched == 2 && installed && tb_break_native_retire(fixture.breakpoints, installed));
    drain(&fixture);
    CHECK(tb_break_native_forget(fixture.breakpoints, installed));
    CHECK(tb_break_native_forget(fixture.breakpoints, original));
    CHECK(tb_break_native_forget(fixture.breakpoints, temporary));
    CHECK(tb_setup_capture_native_remove(restored, group));
    CHECK(tb_setup_capture_native_count(restored) == 3);
    CHECK(tb_setup_capture_native_remove(restored, watch_id));
    CHECK(tb_setup_capture_native_count(restored) == 2);
    TbSymbolEvidenceFact_t *support = tb_symbol_prepared_support(fixture.source);
    CHECK(support && tb_symbol_evidence_withdraw(support));
    tb_symbol_evidence_release(support);
    for (size_t i = 0; i < tb_setup_capture_native_count(restored); ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(restored, i);
        CHECK(!tb_setup_capture_native_fact(restored, entry->id));
        CHECK(!tb_setup_capture_native_ready(restored, entry->id, fixture.artifacts));
    }
    tb_setup_capture_native_clear(restored);
    tb_setup_capture_destroy(restored);
    tb_setup_capture_destroy(capture);
    free(decoded);
    tb_memory_destroy(memory);
    tb_memory_destroy(restored_memory);
    tb_variables_destroy(variables);
    tb_variables_destroy(restored_variables);
    CHECK(tb_symbol_budget_release(&fixture.frontend, charge));
    finish(&fixture);
}


int main(int argc, char *argv[])
{
    CHECK(argc == 2);
    unread_persistence(argv[1]);
    persistence(argv[1]);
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
