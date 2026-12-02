#define _POSIX_C_SOURCE 200809L
#include "model/variables.h"
#include "symbol/scalar_type.h"
#include "tui/setup_capture.h"
#include "../support/check.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    TbGdb_t               *gdb;
    TbContext_t           *context;
    TbVariables_t         *variables;
    TbMemory_t            *memory;
    TbSymbolBudget_t       frontend;
    TbSymbolBudget_t       evidence_budget;
    TbSymbolBudget_t       construction;
    TbSymbolBudget_t       prepared_budget;
    TbSymbolArtifactIds_t  artifact_ids;
    TbSymbolEvidenceIds_t  evidence_ids;
    TbSymbolArtifacts_t   *artifacts;
    TbSymbolEvidence_t    *evidence;
    TbSymbolPrepared_t    *prepared;
    TbSymbolPreparedFact_t *selection;
    TbSymbolRuntimeImages_t *images;
    TbSymbolArtifactCapture_t capture;
    uint64_t               identities;
    uint64_t               context_id;
    uint64_t               content;
    uint64_t               receipt;
    unsigned               replies;
    bool                   allow;
    bool                   representation;
    char                   path[64];
    char                   trace[64];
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


static bool prepare(void *user, const TbSymbolPreparedView_t *selection,
                      TbNativeWatchOperation_e operation, TbNativeWatchProof_t *proof)
{
    Fixture_t *fixture = user;
    (void)operation;
    if (selection->location.record.content_id != fixture->content)
        return false;
    TbSymbolRuntimeBinding_t binding;
    TbSymbolRuntimeContext_t now = stamp(fixture);
    if (tb_symbol_runtime_image_binding(fixture->images, (TbSymbolRuntimeSelection_t) {
        .receipt = fixture->receipt,
        .section = 5
    }, now, &binding) != TB_SYMBOL_SUCCESS)
        return false;
    *proof = (TbNativeWatchProof_t) {
        .images             = fixture->images,
        .binding            = binding,
        .current            = now,
        .representation     = fixture->representation ? 19 : 0,
        .octets             = true,
        .twos_complement    = true,
        .ieee_binary32      = true,
        .ieee_binary64      = true,
        .ordinary_pointer   = true
    };
    return true;
}


static bool authorize(void *user, const TbSymbolRuntimeLocation_t *location,
                        TbNativeWatchOperation_e operation, uint64_t representation)
{
    Fixture_t *fixture = user;
    (void)operation;
    return fixture->allow && representation == 19 && location->address == 0x1000 && location->bytes == 4;
}


static void emit(void *user, const TbGdbEvent_t *event)
{
    Fixture_t *fixture = user;
    if (!tb_variables_event(fixture->variables, event) && !tb_memory_event(fixture->memory, event))
        (void)tb_context_event(fixture->context, event);
    if (event->kind == TB_GDB_REPLY)
        ++fixture->replies;
}


static void pump(Fixture_t *fixture)
{
    tb_gdb_pump(fixture->gdb, 1);
    tb_context_pump(fixture->context);
    tb_variables_begin(fixture->variables);
    tb_variables_want(fixture->variables, TB_VARIABLE_WATCHES, 0, TB_VARIABLE_NODES);
    tb_variables_pump(fixture->variables);
    tb_memory_pump(fixture->memory);
}


static void drain(Fixture_t *fixture)
{
    uint64_t deadline = tb_gdb_now_ms() + 4000;
    unsigned stable = 0;
    while (stable < 8 && tb_gdb_now_ms() < deadline) {
        pump(fixture);
        const TbContextSnapshot_t *context = tb_context_snapshot(fixture->context);
        if (!tb_gdb_pending(fixture->gdb) && context->ready && !context->stale)
            ++stable;
        else
            stable = 0;
    }
    CHECK(stable == 8);
}


static void command(Fixture_t *fixture, const char *operation, const char *argument)
{
    const char *arguments[] = {argument};
    CHECK(tb_gdb_request(fixture->gdb, operation, arguments, argument ? 1 : 0, TB_GDB_SESSION,
                         999, 1000, NULL));
    drain(fixture);
}


static size_t traffic(Fixture_t *fixture, const char *operation)
{
    FILE *file = fopen(fixture->trace, "r");
    CHECK(file);
    char *line = NULL;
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
    CHECK(tb_symbol_budget_init(&fixture->frontend, 4 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&fixture->evidence_budget, 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&fixture->construction, 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&fixture->prepared_budget, 1024 * 1024, &fixture->frontend));
    fixture->artifacts = tb_symbol_artifacts_create(16, 128, &fixture->artifact_ids, &fixture->frontend);
    fixture->evidence = tb_symbol_evidence_create(fixture->artifacts, &fixture->evidence_ids,
        (TbSymbolEvidenceBudgets_t) {
            .frontend     = &fixture->frontend,
            .evidence     = &fixture->evidence_budget,
            .construction = &fixture->construction
        }, (TbSymbolEvidenceLimits_t) {
            .facts = 16,
            .builds = 4,
            .claims = 16,
            .dependencies = 16
        });
    fixture->prepared = tb_symbol_prepared_create(&fixture->frontend, &fixture->prepared_budget,
                                                   &fixture->identities);
    fixture->images = tb_symbol_runtime_images_create(&fixture->frontend, &fixture->prepared_budget,
                                                       4, 4, &fixture->identities);
    CHECK(fixture->artifacts && fixture->evidence && fixture->prepared && fixture->images);
    (void)snprintf(fixture->path, sizeof(fixture->path), "/tmp/tb-native-watch-XXXXXX");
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
    fixture->context_id = tb_symbol_artifact_prepare(fixture->artifacts, "authored Watch evidence fixture");
    CHECK(fixture->context_id);
    CHECK(tb_symbol_artifact_offer(fixture->artifacts, fixture->context_id, (TbSymbolAcquireOffer_t) {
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
    TbSymbolRecordId_t record = {
        .content_id    = fixture->content,
        .kind          = TB_SYMBOL_RECORD_DIE,
        .section_index = 2,
        .unit_offset   = 0,
        .record_offset = 1
    };
    TbSymbolEvidenceClaim_t claims[2] = {
        {
            .kind          = TB_SYMBOL_CLAIM_LOCATION,
            .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
            .record        = record,
            .section       = 2,
            .offset        = 1,
            .length        = 1,
            .section_bytes = 4,
            .selector      = TB_SYMBOL_PREPARE_DATA
        },
        {
            .kind          = TB_SYMBOL_CLAIM_SCALAR,
            .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
            .record        = record,
            .section       = 2,
            .offset        = 1,
            .length        = 1,
            .section_bytes = 4
        }
    };
    TbSymbolEvidencePlan_t plan;
    TbSymbolEvidenceBuild_t *build = NULL;
    CHECK(tb_symbol_evidence_begin(fixture->evidence, (TbSymbolEvidenceRequest_t) {
        .context = fixture->context_id,
        .request = {
            .request = 1,
            .consumer = 1,
            .revision = fixture->capture.revision,
            .generation = fixture->capture.content_revision
        },
        .process_generation = 1,
        .claims = claims,
        .claim_count = 2
    }, &plan, &build) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    unsigned steps = 0;
    do {
        outcome = tb_symbol_evidence_step(build, 256);
        CHECK(++steps < 100);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolEvidenceFact_t *support = NULL;
    CHECK(tb_symbol_evidence_finish(build, plan, outcome, &support) == TB_SYMBOL_SUCCESS);
    TbSymbolScalarSchema_t scalar = {
        .kind       = TB_SYMBOL_SCALAR_SIGNED,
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
    }, &fixture->selection) == TB_SYMBOL_SUCCESS);
    tb_symbol_evidence_release(support);
}


static void bind(Fixture_t *fixture)
{
    TbSymbolRuntimeContext_t now = stamp(fixture);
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
    CHECK(tb_symbol_runtime_image_publish(fixture->images, (TbSymbolRuntimeImageRequest_t) {
        .capture            = fixture->capture,
        .context            = now,
        .profile            = TB_SYMBOL_MAPPING_BACKEND,
        .correspondence     = 16,
        .instance_evidence  = 17,
        .mapping_evidence   = 18,
        .matching_instances = 1,
        .sections           = &section,
        .section_count      = 1
    }, &fixture->receipt) == TB_SYMBOL_SUCCESS);
}


static void saved_expression_compatibility(Fixture_t *fixture)
{
    TbCode_t         *code = tb_code_create(fixture->gdb, fixture->context);
    TbMemory_t       *memory = tb_memory_create(fixture->gdb, fixture->context);
    TbBreakpoints_t  *breaks = tb_break_create(fixture->gdb);
    TbSetupCapture_t *capture = tb_setup_capture_create(NULL);
    CHECK(code && memory && breaks && capture);
    CHECK(tb_symbol_budget_reserve(&fixture->frontend, tb_memory_storage_bytes()));

    TbLayout_t layout;
    TbDemo_t workspace;
    tb_layout_init(&layout);
    tb_demo_init(&workspace);
    const char *expressions[TB_MAX_PANES];
    for (size_t i = 0; i < TB_MAX_PANES; ++i)
        expressions[i] = "";
    CHECK(tb_memory_draft_native(memory, 3, fixture->selection, "not an expression"));
    CHECK(tb_variables_watch(fixture->variables, "ordinary_counter"));
    CHECK(tb_setup_capture_update(capture, &layout, &workspace, code, memory,
                                  fixture->variables, breaks, expressions));
    const TbSetup_t *saved = tb_setup_capture_current(capture);
    CHECK(saved && saved->watch_count == 1 && tb_setup_capture_native_omissions(capture) == 1);
    CHECK(!strcmp(saved->watches[0].expression, "ordinary_counter"));
    CHECK(tb_setup_capture_memory_omissions(capture) == 1 && !saved->panes[3].memory_expression[0]);
    CHECK(tb_gdb_state(fixture->gdb) == TB_GDB_DISCONNECTED && !tb_gdb_pending(fixture->gdb));
    CHECK(tb_variables_remove(fixture->variables, 1));

    tb_setup_capture_destroy(capture);
    tb_break_destroy(breaks);
    tb_memory_destroy(memory);
    CHECK(tb_symbol_budget_release(&fixture->frontend, tb_memory_storage_bytes()));
    tb_code_destroy(code);
}


static bool memory_prepare(void *user, const TbSymbolPreparedView_t *selection,
                             TbMemoryNativeProof_t *proof)
{
    TbNativeWatchProof_t watch;
    if (!prepare(user, selection, TB_NATIVE_WATCH_READ, &watch))
        return false;
    *proof = (TbMemoryNativeProof_t) {
        .images  = watch.images,
        .binding = watch.binding,
        .current = watch.current
    };

    return true;
}


static void memory_flow(Fixture_t *fixture)
{
    TbMemory_t *memory = fixture->memory;
    CHECK(tb_memory_draft_expression(memory, 0, "0x9999"));
    CHECK(tb_memory_draft_native(memory, 0, fixture->selection, "pointer object storage"));
    TbMemoryDraft_t draft;
    CHECK(tb_memory_draft(memory, 0, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE);
    CHECK(draft.record.content_id == fixture->content && !strcmp(draft.text, "pointer object storage"));
    uint64_t version = draft.revision;
    size_t remaining = fixture->prepared_budget.limit - fixture->prepared_budget.used;
    CHECK(tb_symbol_budget_reserve(&fixture->prepared_budget, remaining));
    CHECK(!tb_memory_draft_native(memory, 0, fixture->selection, "allocation failure"));
    CHECK(tb_symbol_budget_release(&fixture->prepared_budget, remaining));
    CHECK(tb_memory_draft(memory, 0, &draft) && draft.revision == version);
    CHECK(!tb_memory_draft_native(memory, 0, NULL, "invalid"));
    CHECK(tb_memory_draft(memory, 0, &draft) && draft.revision == version);
    CHECK(!tb_memory_view(memory, 0)->configured && !tb_memory_view(memory, 0)->pending);
    size_t reads = traffic(fixture, "-data-read-memory-bytes");
    size_t evaluations = traffic(fixture, "-data-evaluate-expression");
    CHECK(!tb_memory_go(memory, 0));
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads);
    tb_memory_target(memory, true, 64);
    tb_memory_visible(memory, 0, true);
    CHECK(tb_memory_length(memory, 0, 4));
    tb_memory_native_adapter(memory, (TbMemoryNativeAdapter_t) {
        .prepare = memory_prepare,
        .current = current,
        .user    = fixture
    });
    CHECK(tb_memory_go(memory, 0));
    drain(fixture);
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads);
    CHECK(strstr(tb_memory_view(memory, 0)->error, "authorization"));
    TbMemoryRegion_t region = {
        .begin = 0x1000,
        .end   = 0x1004
    };
    CHECK(tb_memory_regions(memory, &region, 1));
    CHECK(tb_memory_go(memory, 0));
    drain(fixture);
    const TbMemoryView_t *view = tb_memory_view(memory, 0);
    CHECK(view->native && view->ready && view->readable == 4 && view->address == 0x1000);
    CHECK(!tb_memory_stale(memory, 0));
    CHECK(traffic(fixture, "-data-read-memory-bytes") == ++reads);
    tb_memory_target(memory, false, 64);
    CHECK(tb_memory_stale(memory, 0));
    tb_memory_target(memory, true, 64);
    CHECK(tb_memory_stale(memory, 0));
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads);
    CHECK(tb_memory_go(memory, 0));
    drain(fixture);
    CHECK(!tb_memory_stale(memory, 0));
    CHECK(view->bytes[0] == 0 && view->bytes[3] == 3);
    CHECK(traffic(fixture, "-data-read-memory-bytes") == ++reads);
    CHECK(traffic(fixture, "-data-evaluate-expression") == evaluations);
    CHECK(!tb_memory_edit_begin(memory, 0, 0x1000, 4));
    CHECK(!tb_memory_browse(memory, 0, 1));
    CHECK(tb_memory_draft_expression(memory, 1, "other draft"));
    CHECK(tb_memory_draft_native(memory, 0, fixture->selection, "replacement"));
    drain(fixture);
    CHECK(view->ready && traffic(fixture, "-data-read-memory-bytes") == reads);
    CHECK(tb_memory_draft(memory, 1, &draft) && !strcmp(draft.text, "other draft"));
    CHECK(tb_memory_go(memory, 0));
    tb_memory_pump(memory);
    CHECK(tb_memory_regions(memory, NULL, 0));
    drain(fixture);
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads && !view->ready);
    CHECK(tb_memory_regions(memory, &region, 1));
    for (unsigned mode = 1; mode <= 7; ++mode) {
        char argument[4];
        (void)snprintf(argument, sizeof(argument), "%u", mode);
        command(fixture, "-memory-mode", argument);
        CHECK(tb_memory_go(memory, 0));
        drain(fixture);
        CHECK(!view->ready);
    }
    command(fixture, "-memory-mode", "0");
    CHECK(tb_memory_range_set(memory, 0, 0, 0x1000, 0x1004, TB_MEMORY_MMIO, 32, "side effects"));
    reads = traffic(fixture, "-data-read-memory-bytes");
    CHECK(tb_memory_go(memory, 0));
    drain(fixture);
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads);
    CHECK(tb_memory_draft(memory, 0, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE);
    CHECK(tb_memory_units(memory, 0, 0x1000, 32));
    CHECK(!tb_memory_view(memory, 0)->native && !tb_memory_go(memory, 0));
    tb_memory_bytes(memory, 0);
    CHECK(tb_memory_draft(memory, 0, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE);
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads);
    CHECK(!traffic(fixture, "-var-") && !traffic(fixture, "-data-write-memory"));
    CHECK(tb_gdb_request(fixture->gdb, "-run", NULL, 0, TB_GDB_SESSION, 999, 1000, NULL));
    uint64_t deadline = tb_gdb_now_ms() + 3000;
    while (tb_gdb_state(fixture->gdb) != TB_GDB_RUNNING && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(tb_gdb_state(fixture->gdb) == TB_GDB_RUNNING);
    CHECK(tb_memory_draft_native(memory, 2, fixture->selection, "running draft"));
    CHECK(!tb_memory_go(memory, 2));
    CHECK(tb_memory_draft(memory, 2, &draft) && draft.kind == TB_MEMORY_DRAFT_NATIVE);
    CHECK(traffic(fixture, "-data-read-memory-bytes") == reads);
    command(fixture, "-stop", NULL);
}


int main(int argc, char **argv)
{
    CHECK(argc == 2);
    Fixture_t fixture = {0};
    selection(&fixture);
    (void)snprintf(fixture.trace, sizeof(fixture.trace), "/tmp/tb-native-watch-trace-XXXXXX");
    int descriptor = mkstemp(fixture.trace);
    CHECK(descriptor >= 0 && close(descriptor) == 0 && unlink(fixture.trace) == 0);
    CHECK(!setenv("TB_FAKE_TRACE", fixture.trace, 1));
    CHECK(!setenv("TB_FAKE_MODE", "context-memory", 1));
    fixture.gdb = tb_gdb_create(emit, &fixture);
    fixture.context = tb_context_create(fixture.gdb);
    fixture.variables = tb_variables_create(fixture.gdb, fixture.context);
    fixture.memory = tb_memory_create(fixture.gdb, fixture.context);
    CHECK(fixture.gdb && fixture.context && fixture.variables && fixture.memory);
    CHECK(tb_symbol_budget_reserve(&fixture.frontend,
                                   tb_variables_storage_bytes() + tb_memory_storage_bytes()));
    CHECK(tb_variables_native_watch(fixture.variables, fixture.selection, "duplicate_counter"));
    CHECK(tb_variables_definitions(fixture.variables) == 1);
    TbWatchDefinition_t definition;
    CHECK(tb_variables_definition(fixture.variables, 0, &definition) && definition.kind == TB_WATCH_NATIVE &&
          !definition.expression[0] && definition.record.content_id == fixture.content);
    char expression[256];
    CHECK(!tb_variables_expression(TB_VARIABLE_WATCHES, fixture.variables, 0,
                                    expression, sizeof(expression)));
    CHECK(tb_gdb_state(fixture.gdb) == TB_GDB_DISCONNECTED);
    saved_expression_compatibility(&fixture);
    tb_variables_reset(fixture.variables);
    CHECK(tb_variables_definitions(fixture.variables) == 1);
    CHECK(tb_variables_definition(fixture.variables, 0, &definition) && definition.kind == TB_WATCH_NATIVE);
    CHECK(tb_gdb_start(fixture.gdb, argv[1], 1000));
    uint64_t deadline = tb_gdb_now_ms() + 3000;
    while (tb_gdb_state(fixture.gdb) != TB_GDB_READY && tb_gdb_now_ms() < deadline)
        pump(&fixture);
    CHECK(tb_gdb_state(fixture.gdb) == TB_GDB_READY);
    tb_variables_visible(fixture.variables, false, true);
    tb_variables_target(fixture.variables, true);
    command(&fixture, "-stop", NULL);
    CHECK(traffic(&fixture, "-var-") == 0 && traffic(&fixture, "-data-read-memory") == 0);
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(!traffic(&fixture, "-data-read-memory"));
    bind(&fixture);
    tb_variables_native_adapter(fixture.variables, (TbNativeWatchAdapter_t) {
        .prepare   = prepare,
        .current   = current,
        .authorize = authorize,
        .user      = &fixture
    });
    fixture.allow = fixture.representation = true;
    bool memory_only = getenv("TB_NATIVE_MEMORY_ONLY") != NULL;
    if (memory_only) {
        memory_flow(&fixture);
        goto disconnect;
    }
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    const TbVariable_t *row = tb_variables_row(fixture.variables, TB_VARIABLE_WATCHES, 0);
    CHECK(row && row->native && row->fresh && !strcmp(row->value, "50462976"));
    size_t reads = traffic(&fixture, "-data-read-memory-bytes");
    CHECK(reads == 1 && !traffic(&fixture, "-var-"));
    for (unsigned i = 0; i < TB_VARIABLE_FORMATS; ++i)
        CHECK(tb_variables_format(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-read-memory-bytes") == reads);
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    tb_variables_pump(fixture.variables);
    fixture.allow = false;
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-read-memory-bytes") == reads);
    fixture.allow = true;
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    fixture.representation = false;
    reads = traffic(&fixture, "-data-read-memory-bytes");
    CHECK(tb_variables_native_unavailable(fixture.variables, 0));
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-read-memory-bytes") == reads);
    fixture.representation = true;
    for (unsigned mode = 1; mode <= 7; ++mode) {
        char argument[4];
        (void)snprintf(argument, sizeof(argument), "%u", mode);
        command(&fixture, "-memory-mode", argument);
        CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
        drain(&fixture);
        row = tb_variables_row(fixture.variables, TB_VARIABLE_WATCHES, 0);
        CHECK(row && !row->fresh && !strcmp(row->value, "50462976"));
        CHECK(strstr(tb_variables_native_status(fixture.variables, 0), "Read failed"));
    }
    command(&fixture, "-memory-mode", "8");
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(!tb_variables_row(fixture.variables, TB_VARIABLE_WATCHES, 0)->fresh);
    command(&fixture, "-memory-mode", "0");
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(tb_variables_edit_begin(fixture.variables, TB_VARIABLE_WATCHES, 0));
    CHECK(!tb_variables_edit_apply(fixture.variables, "2147483648"));
    tb_variables_edit_cancel(fixture.variables);
    CHECK(!traffic(&fixture, "-data-write-memory"));
    CHECK(tb_variables_edit_begin(fixture.variables, TB_VARIABLE_WATCHES, 0));
    CHECK(tb_variables_edit_apply(fixture.variables, "42"));
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-write-memory-bytes") == 1);
    CHECK(tb_variables_edit_state(fixture.variables) == TB_VARIABLE_EDIT_ACKNOWLEDGED);
    reads = traffic(&fixture, "-data-read-memory-bytes");
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-read-memory-bytes") == reads);
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(tb_variables_edit_state(fixture.variables) == TB_VARIABLE_EDIT_NONE);
    CHECK(strstr(tb_variables_native_status(fixture.variables, 0), "bytes differ"));
    CHECK(!traffic(&fixture, "-var-") && !traffic(&fixture, "-data-evaluate-expression"));
    command(&fixture, "-memory-mode", "9");
    CHECK(tb_variables_edit_begin(fixture.variables, TB_VARIABLE_WATCHES, 0));
    CHECK(tb_variables_edit_apply(fixture.variables, "43"));
    drain(&fixture);
    CHECK(tb_variables_edit_state(fixture.variables) == TB_VARIABLE_EDIT_UNCERTAIN);
    CHECK(tb_context_write_blocked(fixture.context));
    CHECK(!tb_variables_edit_begin(fixture.variables, TB_VARIABLE_WATCHES, 0));
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(tb_variables_edit_state(fixture.variables) == TB_VARIABLE_EDIT_UNCERTAIN);
    CHECK(tb_variables_edit_reconcile(fixture.variables));
    CHECK(!tb_context_write_blocked(fixture.context));
    command(&fixture, "-memory-mode", "0");
    size_t writes = traffic(&fixture, "-data-write-memory-bytes");
    CHECK(tb_variables_edit_begin(fixture.variables, TB_VARIABLE_WATCHES, 0));
    CHECK(tb_variables_edit_apply(fixture.variables, "44"));
    tb_variables_pump(fixture.variables);
    fixture.allow = false;
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-write-memory-bytes") == writes);
    CHECK(!tb_context_write_blocked(fixture.context));
    fixture.allow = true;
    tb_symbol_runtime_image_withdraw(fixture.images, fixture.receipt);
    pump(&fixture);
    CHECK(!tb_variables_row(fixture.variables, TB_VARIABLE_WATCHES, 0)->fresh);
    reads = traffic(&fixture, "-data-read-memory-bytes");
    CHECK(tb_variables_read(fixture.variables, TB_VARIABLE_WATCHES, 0));
    drain(&fixture);
    CHECK(traffic(&fixture, "-data-read-memory-bytes") == reads);
disconnect:
    tb_gdb_close(fixture.gdb);
    deadline = tb_gdb_now_ms() + 3000;
    while (tb_gdb_state(fixture.gdb) != TB_GDB_DISCONNECTED && tb_gdb_now_ms() < deadline)
        pump(&fixture);
    CHECK(tb_gdb_state(fixture.gdb) == TB_GDB_DISCONNECTED);
    tb_variables_reset(fixture.variables);
    CHECK(tb_variables_definitions(fixture.variables) == 1);
    CHECK(strstr(tb_variables_native_unavailable(fixture.variables, 0), "qualified"));
    tb_memory_reset(fixture.memory);
    if (memory_only) {
        TbMemoryDraft_t retained;
        CHECK(tb_memory_draft(fixture.memory, 0, &retained) && retained.kind == TB_MEMORY_DRAFT_NATIVE);
        CHECK(!tb_memory_go(fixture.memory, 0));
    }
    tb_memory_destroy(fixture.memory);
    tb_variables_destroy(fixture.variables);
    CHECK(tb_symbol_budget_release(&fixture.frontend,
                                   tb_variables_storage_bytes() + tb_memory_storage_bytes()));
    tb_context_destroy(fixture.context);
    CHECK(tb_gdb_destroy(fixture.gdb));
    CHECK(tb_symbol_runtime_images_destroy(fixture.images));
    tb_symbol_prepared_release(fixture.selection);
    CHECK(tb_symbol_prepared_destroy(fixture.prepared));
    unsigned steps = 0;
    while (tb_symbol_evidence_collect(fixture.evidence))
        CHECK(++steps < 10000);
    CHECK(tb_symbol_evidence_destroy(fixture.evidence));
    CHECK(tb_symbol_artifact_close(fixture.artifacts, fixture.context_id));
    TbSymbolArtifactCleanup_t cleanup;
    CHECK(tb_symbol_artifact_evict(fixture.artifacts, fixture.content, &cleanup));
    CHECK(!unlink(fixture.path) && tb_symbol_artifact_backing_cleaned(fixture.artifacts, cleanup));
    CHECK(tb_symbol_artifacts_destroy(fixture.artifacts));
    CHECK(!fixture.frontend.used);
    CHECK(!unlink(fixture.trace) && !unsetenv("TB_FAKE_TRACE") && !unsetenv("TB_FAKE_MODE"));
    puts(memory_only ? "PASS native Memory drafts, exact guarded Go, full-range consent, failures and retention"
                     : "PASS exact native Watch intent, authorized byte reads, local formats, guarded edits and verification");
    return 0;
}
