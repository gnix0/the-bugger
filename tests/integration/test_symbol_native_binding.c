#define _POSIX_C_SOURCE 200809L
#include "model/symbol_adapters.h"
#include "session/session.h"
#include "symbol/worker.h"
#include "tui/setup_capture.h"
#include "../support/check.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    TbSymbolBudget_t      frontend;
    TbSymbolArtifactIds_t ids;
    TbSymbolHelper_t     *helper;
    TbSymbolArtifacts_t  *artifacts;
    TbSymbolBrowser_t    *browser;
    TbSession_t          *session;
    uint64_t              context;
} Fixture_t;

static unsigned requests;
static unsigned reads;
static unsigned expressions;

bool __real_tb_gdb_request(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token);
bool __wrap_tb_gdb_request(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token);
bool __real_tb_gdb_request_guarded(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token,
    tb_gdb_dispatch_guard_fn guard, void *guard_context);
bool __wrap_tb_gdb_request_guarded(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token,
    tb_gdb_dispatch_guard_fn guard, void *guard_context);
bool __real_tb_gdb_request_rejectable(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token);
bool __wrap_tb_gdb_request_rejectable(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token);
bool __real_tb_gdb_request_rejectable_guarded(TbGdb_t *gdb, const char *operation,
    const char *const args[], size_t count, TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms,
    uint64_t *token, tb_gdb_dispatch_guard_fn guard, void *guard_context);
bool __wrap_tb_gdb_request_rejectable_guarded(TbGdb_t *gdb, const char *operation,
    const char *const args[], size_t count, TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms,
    uint64_t *token, tb_gdb_dispatch_guard_fn guard, void *guard_context);
bool __real_tb_gdb_cli_request(TbGdb_t *gdb, TbGdbCliCommand_t command, TbGdbScope_e scope, uint64_t cookie,
    unsigned timeout_ms, uint64_t *token);
bool __wrap_tb_gdb_cli_request(TbGdb_t *gdb, TbGdbCliCommand_t command, TbGdbScope_e scope, uint64_t cookie,
    unsigned timeout_ms, uint64_t *token);

static void record(const char *operation)
{
    ++requests;
    if (!strcmp(operation, "-data-read-memory-bytes"))
        ++reads;
    if (!strncmp(operation, "-var-", 5) || !strcmp(operation, "-data-evaluate-expression"))
        ++expressions;
}


bool __wrap_tb_gdb_request(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token)
{
    record(operation);
    return __real_tb_gdb_request(gdb, operation, args, count, scope, cookie, timeout_ms, token);
}


bool __wrap_tb_gdb_request_guarded(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token,
    tb_gdb_dispatch_guard_fn guard, void *guard_context)
{
    record(operation);
    return __real_tb_gdb_request_guarded(gdb, operation, args, count, scope, cookie, timeout_ms,
        token, guard, guard_context);
}


bool __wrap_tb_gdb_request_rejectable(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token)
{
    record(operation);
    return __real_tb_gdb_request_rejectable(gdb, operation, args, count, scope, cookie, timeout_ms, token);
}


bool __wrap_tb_gdb_request_rejectable_guarded(TbGdb_t *gdb, const char *operation,
    const char *const args[], size_t count, TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms,
    uint64_t *token, tb_gdb_dispatch_guard_fn guard, void *guard_context)
{
    record(operation);
    return __real_tb_gdb_request_rejectable_guarded(gdb, operation, args, count, scope, cookie,
        timeout_ms, token, guard, guard_context);
}


bool __wrap_tb_gdb_cli_request(TbGdb_t *gdb, TbGdbCliCommand_t command, TbGdbScope_e scope, uint64_t cookie,
    unsigned timeout_ms, uint64_t *token)
{
    ++requests;
    return __real_tb_gdb_cli_request(gdb, command, scope, cookie, timeout_ms, token);
}


static void dump(Fixture_t *fixture)
{
    fprintf(stderr, "Session %s: %s; browser: %s; helper: %s\n",
        tb_session_state_name(fixture->session), tb_session_message(fixture->session),
        tb_symbol_browser_status(fixture->browser), tb_symbol_helper_error(fixture->helper));
    for (size_t i = 0; i < tb_session_log_count(fixture->session); ++i)
        fprintf(stderr, "%s\n", tb_session_log_line(fixture->session, i));
}


static bool current(void *user, TbSymbolNativeContext_t *context)
{
    return tb_session_symbol_native_context(user, context);
}


static void pump(Fixture_t *fixture)
{
    tb_session_pump(fixture->session, 0);
    tb_symbol_helper_pump_with_release(fixture->helper, tb_symbol_browser_receive,
        tb_symbol_browser_released, fixture->browser);
    for (unsigned i = 0; i < 64; ++i)
        (void)tb_symbol_browser_step(fixture->browser);
    struct pollfd fds[2];
    size_t count = tb_symbol_helper_pollfds(fixture->helper, fds);
    int result = poll(fds, (nfds_t)count, tb_symbol_helper_timeout(fixture->helper, 1));
    CHECK(result >= 0 || errno == EINTR);
}


static void idle(Fixture_t *fixture)
{
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(fixture->session));
        if (tb_session_state(fixture->session) == TB_SESSION_STOPPED && context->ready && !context->stale &&
            tb_break_ready(tb_session_breakpoints(fixture->session)) &&
            !tb_break_busy(tb_session_breakpoints(fixture->session))) {
            for (unsigned i = 0; i < 20; ++i)
                pump(fixture);
            return;
        }
    }
    dump(fixture);
    CHECK(false);
}


static void start(Fixture_t *fixture, const char *path)
{
    fixture->session = tb_session_create();
    CHECK(fixture->session);
    CHECK(tb_session_start(fixture->session, &(TbSessionConfig_t) {
        .kind       = TB_SESSION_LOCAL,
        .gdb        = "gdb",
        .executable = path
    }));
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline &&
           (tb_session_state(fixture->session) != TB_SESSION_READY ||
            !tb_break_ready(tb_session_breakpoints(fixture->session))))
        pump(fixture);
    if (tb_session_state(fixture->session) != TB_SESSION_READY)
        dump(fixture);
    CHECK(tb_session_state(fixture->session) == TB_SESSION_READY);
    tb_context_visible(tb_session_context(fixture->session), true, true);
    CHECK(tb_break_add(tb_session_breakpoints(fixture->session), "main", false));
    deadline = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < deadline &&
           (!tb_break_count(tb_session_breakpoints(fixture->session)) ||
            tb_break_busy(tb_session_breakpoints(fixture->session))))
        pump(fixture);
    CHECK(tb_break_count(tb_session_breakpoints(fixture->session)) == 1);
    CHECK(tb_session_continue(fixture->session));
    idle(fixture);
    TbSymbolNativeContext_t context;
    CHECK(tb_session_symbol_native_context(fixture->session, &context));
    CHECK(context.qualification == TB_GDB_GUARD_QUALIFIED && context.current.stopped);
    CHECK(tb_symbol_browser_native_context(fixture->browser, current, fixture->session));
}


static void open_artifact(Fixture_t *fixture, const char *path)
{
    uint64_t previous = 0;
    for (size_t i = 0; i < tb_symbol_browser_count(fixture->browser); ++i) {
        TbSymbolBrowserArtifact_t artifact;
        CHECK(tb_symbol_browser_artifact(fixture->browser, i, &artifact));
        if (artifact.context > previous)
            previous = artifact.context;
    }
    CHECK(tb_symbol_browser_open(fixture->browser, path) == TB_SYMBOL_ADMITTED);
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        TbSymbolBrowserArtifact_t artifact;
        for (size_t i = 0; i < tb_symbol_browser_count(fixture->browser); ++i) {
            if (tb_symbol_browser_artifact(fixture->browser, i, &artifact) &&
                artifact.context > previous && artifact.state == TB_SYMBOL_BROWSER_OPEN &&
                strcmp(artifact.origin, path) == 0) {
                fixture->context = artifact.context;
                return;
            }
        }
    }
    dump(fixture);
    CHECK(false);
}


static TbSymbolPreparedFact_t *prepare(Fixture_t *fixture, const char *name, TbSymbolPrepareAction_e action)
{
    TbSymbolSearchRequest_t defaults;
    tb_symbol_search_defaults(&defaults);
    TbSymbolBrowserSearch_t request = {
        .selected = fixture->context,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
        .filters  = {
            .kinds      = defaults.kinds,
            .roles      = defaults.roles,
            .provenance = defaults.provenance,
            .origins    = defaults.origins,
            .name       = {
                .text = {
                    .data  = (const unsigned char *)name,
                    .bytes = strlen(name)
                },
                .mode = TB_SYMBOL_MATCH_EXACT
            }
        }
    };
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 30000;
    while (tb_gdb_now_ms() < deadline &&
           tb_symbol_browser_query_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    TbSymbolMergedView_t view;
    bool historical;
    CHECK(tb_symbol_browser_view(fixture->browser, 0, &view, &historical) && !historical && view.total == 1);
    CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {0}, action) ==
        TB_SYMBOL_SUCCESS);
    deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
           tb_symbol_browser_prepare_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    if (tb_symbol_browser_prepare_outcome(fixture->browser, 0) != TB_SYMBOL_SUCCESS)
        dump(fixture);
    CHECK(tb_symbol_browser_prepare_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedFact_t *fact = tb_symbol_browser_prepared(fixture->browser, 0);
    CHECK(fact);
    return fact;
}


static void bind_image(Fixture_t *fixture, TbSymbolPreparedFact_t *fact)
{
    unsigned before = requests;
    CHECK(tb_symbol_browser_bind_native(fixture->browser, 0, fact) == TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
           tb_symbol_browser_bind_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    if (tb_symbol_browser_bind_outcome(fixture->browser, 0) != TB_SYMBOL_SUCCESS) {
        fprintf(stderr, "Bind outcome %u\n", tb_symbol_browser_bind_outcome(fixture->browser, 0));
        dump(fixture);
    }
    CHECK(tb_symbol_browser_bind_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS);
    CHECK(requests == before);
}


static TbNativeWatchView_t read_watch(Fixture_t *fixture, size_t row)
{
    TbVariables_t *variables = tb_session_variables(fixture->session);
    uint64_t settle = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < settle &&
           (!tb_variables_settled(variables, TB_VARIABLE_WATCHES) ||
            tb_variables_native_unavailable(variables, row)))
        pump(fixture);
    unsigned before = reads;
    unsigned previous_expressions = expressions;
    CHECK(tb_variables_read(variables, TB_VARIABLE_WATCHES, row));
    uint64_t deadline = tb_gdb_now_ms() + 5000;
    TbNativeWatchView_t sample = {0};
    TbSymbolPreparedView_t intent;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_variables_native_sample(variables, row, &sample, &intent) && sample.fresh && !sample.pending)
            break;
    }
    if (!sample.fresh)
        fprintf(stderr, "Watch %zu: %s; %s\n", row, tb_variables_native_status(variables, row), sample.error);
    CHECK(sample.fresh && !sample.pending && sample.outcome == TB_SYMBOL_SUCCESS);
    CHECK(reads == before + 1 && expressions == previous_expressions);
    return sample;
}


static void unavailable_read(Fixture_t *fixture)
{
    TbVariables_t *variables = tb_session_variables(fixture->session);
    unsigned before = requests;
    CHECK(tb_variables_read(variables, TB_VARIABLE_WATCHES, 0));
    uint64_t deadline = tb_gdb_now_ms() + 5000;
    TbNativeWatchView_t sample = {0};
    TbSymbolPreparedView_t intent;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_variables_native_sample(variables, 0, &sample, &intent) &&
            sample.outcome != TB_SYMBOL_PENDING)
            break;
    }
    CHECK(!sample.fresh && !sample.pending && sample.outcome == TB_SYMBOL_UNSUPPORTED);
    CHECK(requests == before);
}


static void edit_watch(Fixture_t *fixture, const char *value)
{
    TbVariables_t *variables = tb_session_variables(fixture->session);
    unsigned before = reads;
    CHECK(tb_variables_edit_begin(variables, TB_VARIABLE_WATCHES, 0));
    CHECK(tb_variables_edit_state(variables) == TB_VARIABLE_EDIT_READY);
    CHECK(tb_variables_edit_apply(variables, value));
    uint64_t deadline = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < deadline && tb_variables_edit_state(variables) != TB_VARIABLE_EDIT_ACKNOWLEDGED)
        pump(fixture);
    CHECK(tb_variables_edit_state(variables) == TB_VARIABLE_EDIT_ACKNOWLEDGED && reads == before);
    pump(fixture);
    CHECK(reads == before);
}


static void scalars(Fixture_t *fixture)
{
    static const struct {
        const char *name;
        unsigned    bytes;
        uint64_t    bits;
    } cases[] = {
        {
            .name  = "symbol_result",
            .bytes = 4,
            .bits  = 0
        },
        {
            .name  = "native_scalar_boolean",
            .bytes = 1,
            .bits  = 1
        },
        {
            .name  = "native_scalar_single",
            .bytes = 4,
            .bits  = UINT64_C(0x3fc00000)
        },
        {
            .name  = "native_scalar_double",
            .bytes = 8,
            .bits  = UINT64_C(0xc004000000000000)
        },
        {
            .name  = "native_scalar_constant",
            .bytes = 8,
            .bits  = 9
        }
    };
    TbVariables_t *variables = tb_session_variables(fixture->session);
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        TbSymbolPreparedFact_t *fact = prepare(fixture, cases[i].name, TB_SYMBOL_PREPARE_WATCH);
        unsigned before = requests;
        CHECK(tb_variables_native_watch(variables, fact, cases[i].name));
        CHECK(requests == before);
        TbNativeWatchView_t sample = read_watch(fixture, 0);
        CHECK(sample.raw_bytes == cases[i].bytes);
        uint64_t bits = 0;
        for (size_t j = 0; j < sample.raw_bytes; ++j)
            bits |= (uint64_t)sample.raw[j] << (unsigned)(j * 8);
        CHECK(bits == cases[i].bits);
        if (!strcmp(cases[i].name, "native_scalar_constant"))
            CHECK(!tb_variables_edit_begin(variables, TB_VARIABLE_WATCHES, 0));
        if (!strcmp(cases[i].name, "native_scalar_single")) {
            edit_watch(fixture, "1.000000059604644775390625");
            sample = read_watch(fixture, 0);
            CHECK(sample.verified && sample.raw[0] == 0 && sample.raw[1] == 0 &&
                  sample.raw[2] == 0x80 && sample.raw[3] == 0x3f);
        }
        CHECK(tb_variables_remove(variables, 0));
        tb_symbol_prepared_release(fact);
    }
    puts("PASS native boolean, enum, IEEE scalars, BSS and const storage; explicit write verification");
}


static void memory(Fixture_t *fixture)
{
    TbSymbolPreparedFact_t *fact = prepare(fixture, "native_scalar_pointer", TB_SYMBOL_PREPARE_MEMORY);
    TbMemory_t *model = tb_session_memory(fixture->session);
    tb_memory_native_adapter(model, tb_symbol_native_memory_adapter(fixture->browser));
    TbSymbolPreparedView_t selection;
    TbSymbolNativeResolved_t resolved;
    CHECK(tb_symbol_prepared_view(fact, &selection));
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &resolved));
    TbSymbolRuntimeLocation_t location;
    CHECK(tb_symbol_runtime_resolve(fact, resolved.binding, resolved.current, 8, &location) == TB_SYMBOL_SUCCESS);
    unsigned before = requests;
    CHECK(tb_memory_definition(model, 0, 16, 1));
    tb_memory_visible(model, 0, true);
    /* Session startup already supplies its independent ordinary native ranges.
     * Revoke those to prove the new binding cannot recreate access permission. */
    CHECK(tb_memory_regions(model, NULL, 0));
    CHECK(tb_memory_draft_native(model, 0, fact, "pointer object"));
    CHECK(tb_memory_go(model, 0));
    uint64_t denied = tb_gdb_now_ms() + 5000;
    while (tb_memory_view(model, 0)->pending && tb_gdb_now_ms() < denied)
        pump(fixture);
    CHECK(!tb_memory_view(model, 0)->pending && !tb_memory_view(model, 0)->ready &&
        tb_memory_view(model, 0)->error[0] && requests == before);
    CHECK(tb_memory_range_set(model, 0, 0, location.address, location.address + 16,
        TB_MEMORY_ORDINARY, 0, "Explicit fixture main-image storage review"));
    CHECK(tb_memory_range_authorize(model, 0, 0));
    CHECK(requests == before);
    CHECK(tb_memory_go(model, 0));
    uint64_t deadline = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < deadline && !tb_memory_view(model, 0)->ready)
        pump(fixture);
    const TbMemoryView_t *view = tb_memory_view(model, 0);
    CHECK(view->ready && view->native && view->address == location.address && view->readable == 16);
    CHECK(requests == before + 1);
    tb_memory_clear(model, 0);
    tb_symbol_prepared_release(fact);
    puts("PASS pointer-object Memory draft has no access; Go retains separate exact range consent");
}


static void breakpoint(Fixture_t *fixture)
{
    TbBreakpoints_t *model = tb_session_breakpoints(fixture->session);
    TbSymbolPreparedFact_t *fact = prepare(fixture, "main", TB_SYMBOL_PREPARE_BREAKPOINT);
    tb_break_native_adapter(model, tb_symbol_native_break_adapter(fixture->browser));
    uint64_t set = 0;
    CHECK(tb_break_native_add(model, (TbNativeBreakRequest_t) {
        .facts = &fact,
        .count = 1
    }, &set));
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    TbNativeBreakView_t view = {0};
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED)
            break;
    }
    if (view.state != TB_NATIVE_BREAK_INSTALLED)
        fprintf(stderr, "Native breakpoint: %s / %s\n", view.reason, tb_break_message(model));
    CHECK(view.state == TB_NATIVE_BREAK_INSTALLED && view.set == set);
    char backend[sizeof(view.backend)];
    memcpy(backend, view.backend, sizeof(backend));
    bind_image(fixture, fact);
    CHECK(tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED &&
        !strcmp(view.backend, backend));
    CHECK(tb_session_step(fixture->session, TB_STEP_OVER, true));
    idle(fixture);
    CHECK(tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED);
    bind_image(fixture, fact);
    CHECK(tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED &&
        !strcmp(view.backend, backend));
    CHECK(tb_break_native_retire(model, set));
    deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_RETIRED)
            break;
    }
    CHECK(view.state == TB_NATIVE_BREAK_RETIRED);
    idle(fixture);
    CHECK(tb_break_count(model) == 1 && !tb_break_owned(model, backend));
    CHECK(tb_break_native_forget(model, set));
    tb_symbol_prepared_release(fact);
    puts("PASS native exact breakpoint installation, stop/rebind ownership and isolated retirement");
}


static void source_saved_match(Fixture_t *fixture, TbSymbolPreparedFact_t *source)
{
    TbSetupCapture_t *capture = tb_setup_capture_create(NULL);
    CHECK(capture);
    TbLayout_t layout;
    TbDemo_t workspace;
    tb_layout_init(&layout);
    tb_demo_init(&workspace);
    const char *inputs[TB_MAX_PANES];
    for (size_t i = 0; i < TB_MAX_PANES; ++i)
        inputs[i] = "";
    CHECK(tb_setup_capture_update(capture, &layout, &workspace, tb_session_code(fixture->session),
        tb_session_memory(fixture->session), tb_session_variables(fixture->session),
        tb_session_breakpoints(fixture->session), inputs));
    unsigned before = requests;
    CHECK(tb_setup_capture_symbols(capture, (TbSetupNativeCapture_t) {
        .artifacts   = fixture->artifacts,
        .memory      = tb_session_memory(fixture->session),
        .variables   = tb_session_variables(fixture->session),
        .breakpoints = tb_session_breakpoints(fixture->session)
    }));
    json_object *document = tb_setup_encode(tb_setup_capture_current(capture));
    CHECK(document);
    TbSetup_t *saved = tb_setup_decode(document);
    CHECK(saved && json_object_put(document) == 1 && requests == before);
    TbSetupCapture_t *reloaded = tb_setup_capture_create(saved);
    TbSession_t *inert = tb_session_create();
    CHECK(reloaded && inert && tb_setup_capture_restore(reloaded, saved, &layout, &workspace,
        tb_session_code(inert), tb_session_memory(inert), tb_session_variables(inert)));
    const TbSetupNative_t *origin = NULL;
    uint64_t line = 0;
    for (size_t i = 0; i < saved->native_count; ++i) {
        const TbSetupNative_t *entry = tb_setup_capture_native_entry(reloaded, i);
        CHECK(entry && !tb_setup_capture_native_ready(reloaded, entry->id, fixture->artifacts));
        if (entry->kind == TB_SETUP_NATIVE_SOURCE && entry->group)
            origin = entry;
        if (entry->kind == TB_SETUP_NATIVE_BREAKPOINT && entry->group)
            line = entry->location.line;
    }
    CHECK(origin && line && tb_setup_capture_native_associate(reloaded, origin, fixture->artifacts, source));
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, source, line) == TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS);
    CHECK(tb_setup_capture_native_match_set(reloaded, origin, fixture->artifacts,
        tb_session_breakpoints(fixture->session)));
    CHECK(tb_setup_capture_native_ready(reloaded, origin->id, fixture->artifacts) && requests == before);
    tb_setup_capture_destroy(reloaded);
    CHECK(tb_session_destroy(inert));
    tb_setup_capture_destroy(capture);
    free(saved);
    puts("PASS saved Source set reloads inert; explicit exact complete-set reassociation issues zero MI");
}


static void compiled_source(Fixture_t *fixture)
{
    TbSymbolPreparedFact_t *code = prepare(fixture, "main", TB_SYMBOL_PREPARE_BREAKPOINT);
    bind_image(fixture, code);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {0}) == TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_detail_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_detail_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedFact_t *source = NULL;
    CHECK(tb_symbol_browser_prepare_source(fixture->browser, (TbSymbolBrowserPosition_t) {0}, &source) ==
        TB_SYMBOL_SUCCESS);
    TbSymbolPreparedView_t selection;
    CHECK(tb_symbol_prepared_view(source, &selection));
    unsigned before = requests;
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, source, selection.location.line) ==
        TB_SYMBOL_SUCCESS);
    deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    if (tb_symbol_browser_compile_outcome(fixture->browser, 0) != TB_SYMBOL_SUCCESS)
        fprintf(stderr, "Compiled Source outcome %u\n", tb_symbol_browser_compile_outcome(fixture->browser, 0));
    CHECK(tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS && requests == before);
    TbSymbolPreparedFact_t *facts[TB_BREAK_ROWS];
    size_t count = 0;
    uint64_t proposed = 0;
    CHECK(tb_symbol_browser_compiled_source(fixture->browser, &selection, selection.location.line,
        facts, TB_BREAK_ROWS, &count, &proposed) && count && proposed >= selection.location.line);
    TbSymbolPreparedView_t row;
    CHECK(tb_symbol_prepared_view(facts[0], &row) && row.action == TB_SYMBOL_PREPARE_BREAKPOINT &&
        row.location.line == proposed && row.location.path &&
        strcmp(row.location.path, selection.location.path) == 0);
    size_t sentinel = SIZE_MAX;
    CHECK(!tb_symbol_browser_compiled_source(fixture->browser, &selection, selection.location.line,
        facts, count - 1, &sentinel, &proposed) && sentinel == SIZE_MAX);
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, source, selection.location.line + 1) ==
        TB_SYMBOL_SUCCESS);
    tb_symbol_browser_cancel(fixture->browser, 0);
    deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_CANCELLED && requests == before);
    CHECK(tb_symbol_browser_compiled_source(fixture->browser, &selection, selection.location.line,
        facts, TB_BREAK_ROWS, &count, &proposed));
    for (unsigned i = 0; i < 8; ++i)
        pump(fixture);
    size_t reservation = fixture->frontend.limit - fixture->frontend.used;
    CHECK(tb_symbol_budget_reserve(&fixture->frontend, reservation));
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, source, selection.location.line + 1) ==
        TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(tb_symbol_budget_release(&fixture->frontend, reservation));
    CHECK(tb_symbol_browser_compiled_source(fixture->browser, &selection, selection.location.line,
        facts, TB_BREAK_ROWS, &count, &proposed) && requests == before);

    TbBreakpoints_t *model = tb_session_breakpoints(fixture->session);
    tb_break_native_adapter(model, tb_symbol_native_break_adapter(fixture->browser));
    uint64_t set = 0;
    CHECK(tb_break_native_source(model, (TbNativeSourceRequest_t) {
        .source         = source,
        .line           = selection.location.line,
        .confirmed_line = proposed
    }, &set, &proposed));
    deadline = tb_gdb_now_ms() + 15000;
    size_t installed = 0;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        installed = 0;
        CHECK(!tb_break_restoration_active(model));
        for (size_t i = 0; i < count; ++i) {
            TbNativeBreakView_t view;
            if (tb_break_native_view(model, i, &view) && view.set == set &&
                view.state == TB_NATIVE_BREAK_INSTALLED)
                ++installed;
        }
        if (installed == count)
            break;
    }
    CHECK(installed == count);
    idle(fixture);
    source_saved_match(fixture, source);
    CHECK(tb_break_native_source_find(model, source, selection.location.line) == set);
    CHECK(tb_break_native_source_find(model, source, proposed) == set);
    CHECK(tb_break_native_retire(model, set));
    deadline = tb_gdb_now_ms() + 15000;
    size_t retired = 0;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        retired = 0;
        for (size_t i = 0; i < count; ++i) {
            TbNativeBreakView_t view;
            if (tb_break_native_view(model, i, &view) && view.state == TB_NATIVE_BREAK_RETIRED)
                ++retired;
        }
        if (retired == count)
            break;
    }
    CHECK(retired == count);
    idle(fixture);
    CHECK(tb_break_count(model) == 1 && tb_break_native_forget(model, set));
    tb_symbol_prepared_release(source);
    tb_symbol_prepared_release(code);
    puts("PASS exact native Source compiled set, inert preparation, complete owned install/retirement");
}


static TbSymbolPreparedFact_t *source_fact(Fixture_t *fixture, const char *name)
{
    TbSymbolPreparedFact_t *code = prepare(fixture, name, TB_SYMBOL_PREPARE_BREAKPOINT);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {0}) == TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_detail_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_detail_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedFact_t *source = NULL;
    CHECK(tb_symbol_browser_prepare_source(fixture->browser, (TbSymbolBrowserPosition_t) {0}, &source) ==
        TB_SYMBOL_SUCCESS);
    tb_symbol_prepared_release(code);
    return source;
}


static void source_run_to(Fixture_t *fixture)
{
    TbSymbolPreparedFact_t *source = source_fact(fixture, "right_value");
    TbSymbolPreparedView_t selection;
    CHECK(tb_symbol_prepared_view(source, &selection));
    unsigned before = requests;
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, source, selection.location.line) ==
        TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS && requests == before);
    TbSymbolPreparedFact_t *facts[TB_BREAK_ROWS];
    size_t count = 0;
    uint64_t proposed = 0;
    CHECK(tb_symbol_browser_compiled_source(fixture->browser, &selection, selection.location.line,
        facts, TB_BREAK_ROWS, &count, &proposed));
    TbSymbolRuntimeContext_t stopped;
    CHECK(tb_session_symbol_runtime_context(fixture->session, &stopped));
    const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(fixture->session));
    char thread[32];
    CHECK(strlen(context->selected_thread) < sizeof(thread));
    (void)snprintf(thread, sizeof(thread), "%s", context->selected_thread);
    TbBreakpoints_t *model = tb_session_breakpoints(fixture->session);
    uint64_t set = 0;
    unsigned prior_reads = reads;
    unsigned prior_expressions = expressions;
    CHECK(tb_break_native_source(model, (TbNativeSourceRequest_t) {
        .source         = source,
        .line           = selection.location.line,
        .confirmed_line = proposed,
        .options = {
            .thread = thread,
            .run_to = true
        }
    }, &set, &proposed));
    deadline = tb_gdb_now_ms() + 15000;
    TbSymbolRuntimeContext_t current = {0};
    size_t retired = 0;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (!tb_session_symbol_runtime_context(fixture->session, &current) ||
            current.generation.stop <= stopped.generation.stop)
            continue;
        retired = 0;
        for (size_t i = 0; i < count; ++i) {
            TbNativeBreakView_t member;
            if (tb_break_native_view(model, i, &member) && member.set == set &&
                member.state == TB_NATIVE_BREAK_RETIRED)
                ++retired;
        }
        if (retired == count)
            break;
    }
    CHECK(current.stopped && current.generation.stop > stopped.generation.stop && retired == count);
    idle(fixture);
    CHECK(tb_break_count(model) == 1 && reads == prior_reads && expressions == prior_expressions);
    CHECK(tb_break_native_forget(model, set));
    tb_symbol_prepared_release(source);
    puts("PASS explicit native Source run-to, new stop and complete owned temporary-set retirement");
}


static void source_boundaries(Fixture_t *fixture, const char *path)
{
    uint64_t original_context = fixture->context;
    open_artifact(fixture, path);
    TbSymbolPreparedFact_t *source = source_fact(fixture, "native_source_256");
    TbSymbolPreparedView_t selection;
    CHECK(tb_symbol_prepared_view(source, &selection) && selection.location.line == 100);
    idle(fixture);
    unsigned before = requests;
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, source, 100) == TB_SYMBOL_SUCCESS);
    uint64_t deadline = tb_gdb_now_ms() + 30000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_SUCCESS && requests == before);
    TbSymbolPreparedFact_t *facts[TB_BREAK_ROWS];
    size_t count = 0;
    uint64_t proposed = 0;
    CHECK(tb_symbol_browser_compiled_source(fixture->browser, &selection, 100, facts, TB_BREAK_ROWS,
        &count, &proposed) && count == 256 && proposed == 100);
    uint64_t previous = 0;
    for (size_t i = 0; i < count; ++i) {
        TbSymbolPreparedView_t row;
        CHECK(tb_symbol_prepared_view(facts[i], &row) && row.location.line == 100 &&
            (!i || row.location.source_row > previous));
        previous = row.location.source_row;
    }
    TbSymbolPreparedFact_t *overflow = source_fact(fixture, "native_source_257");
    idle(fixture);
    before = requests;
    CHECK(tb_symbol_browser_compile_source(fixture->browser, 0, overflow, 200) == TB_SYMBOL_SUCCESS);
    deadline = tb_gdb_now_ms() + 15000;
    while (tb_gdb_now_ms() < deadline &&
        tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING)
        pump(fixture);
    CHECK(tb_symbol_browser_compile_outcome(fixture->browser, 0) == TB_SYMBOL_RESOURCE_FAILURE &&
        requests == before);
    CHECK(tb_symbol_browser_compiled_source(fixture->browser, &selection, 100, facts, TB_BREAK_ROWS,
        &count, &proposed) && count == 256);
    CHECK(tb_symbol_browser_close(fixture->browser, fixture->context));
    CHECK(!tb_symbol_browser_compiled_source(fixture->browser, &selection, 100, facts, TB_BREAK_ROWS,
        &count, &proposed));
    CHECK(!tb_symbol_prepared_view(source, &selection));
    tb_symbol_prepared_release(source);
    tb_symbol_prepared_release(overflow);
    fixture->context = original_context;
    for (unsigned i = 0; i < 100; ++i)
        pump(fixture);
    puts("PASS Source 256-row complete publication, 257-row rejection without prefix and explicit close");
}


static void disassembly(Fixture_t *fixture)
{
    TbSymbolPreparedFact_t *fact = prepare(fixture, "main", TB_SYMBOL_PREPARE_DISASSEMBLY);
    bind_image(fixture, fact);
    TbCode_t *code = tb_session_code(fixture->session);
    CHECK(tb_code_native_adapter(code, tb_symbol_native_code_adapter(fixture->browser)));
    tb_code_visible(code, 1, false, true);
    idle(fixture);
    const TbContextSnapshot_t *context = tb_context_snapshot(tb_session_context(fixture->session));
    char pc[sizeof(context->stopped.address)];
    memcpy(pc, context->stopped.address, sizeof(pc));
    const TbCodeView_t *view = tb_code_view(code, 1);
    uint64_t revision = view->assembly_revision;
    unsigned previous_expressions = expressions;
    CHECK(tb_code_native_selection(code, 1, fact));
    uint64_t deadline = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < deadline && view->assembly_revision == revision)
        pump(fixture);
    if (!view->instruction_count)
        fprintf(stderr, "Disassembly: %s / %s\n", view->assembly_error, tb_code_message(code));
    CHECK(tb_code_native_view(code, 1) && view->assembly_revision > revision && view->instruction_count);
    CHECK(expressions == previous_expressions && !strcmp(context->stopped.address, pc));
    tb_code_clear(code, 1);
    tb_symbol_prepared_release(fact);
    puts("PASS bounded exact native Disassembly without expression lookup or PC changes");
}


static void close_bound_context(Fixture_t *fixture, const char *path)
{
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    while (tb_symbol_browser_pending(fixture->browser) && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(!tb_symbol_browser_pending(fixture->browser));
    uint64_t original_context = fixture->context;
    TbSymbolPreparedFact_t *original = prepare(fixture, "main", TB_SYMBOL_PREPARE_BREAKPOINT);
    bind_image(fixture, original);
    open_artifact(fixture, path);
    CHECK(fixture->context != original_context);
    TbSymbolPreparedFact_t *fact = prepare(fixture, "main", TB_SYMBOL_PREPARE_BREAKPOINT);
    bind_image(fixture, fact);
    TbBreakpoints_t *model = tb_session_breakpoints(fixture->session);
    uint64_t set = 0;
    CHECK(tb_break_native_add(model, (TbNativeBreakRequest_t) {
        .facts = &fact,
        .count = 1
    }, &set));
    TbNativeBreakView_t view = {0};
    deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED)
            break;
    }
    CHECK(view.state == TB_NATIVE_BREAK_INSTALLED);
    unsigned prior_reads = reads;
    unsigned prior_expressions = expressions;
    CHECK(tb_symbol_browser_close(fixture->browser, fixture->context));
    deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_RETIRED)
            break;
    }
    CHECK(view.state == TB_NATIVE_BREAK_RETIRED && reads == prior_reads && expressions == prior_expressions);
    idle(fixture);
    CHECK(tb_break_count(model) == 1 && tb_break_native_forget(model, set));
    TbSymbolPreparedView_t closed;
    CHECK(!tb_symbol_prepared_view(fact, &closed));
    TbSymbolPreparedView_t retained;
    TbSymbolNativeResolved_t proof;
    CHECK(tb_symbol_prepared_view(original, &retained) &&
        tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser), &retained, &proof));
    fixture->context = original_context;
    tb_symbol_prepared_release(fact);
    tb_symbol_prepared_release(original);
    puts("PASS independent same-content contexts; Close retires only owned installation and preserves original binding");
}


static void console(Fixture_t *fixture)
{
    TbSymbolPreparedFact_t *fact = prepare(fixture, "main", TB_SYMBOL_PREPARE_BREAKPOINT);
    TbBreakpoints_t *model = tb_session_breakpoints(fixture->session);
    uint64_t set = 0;
    CHECK(tb_break_native_add(model, (TbNativeBreakRequest_t) {
        .facts = &fact,
        .count = 1
    }, &set));
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    TbNativeBreakView_t installed = {0};
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        if (tb_break_native_view(model, 0, &installed) && installed.state == TB_NATIVE_BREAK_INSTALLED)
            break;
    }
    CHECK(installed.state == TB_NATIVE_BREAK_INSTALLED);
    idle(fixture);
    unsigned before = requests;
    CHECK(tb_session_console_review(fixture->session, "show version"));
    TbGdbConsoleView_t review = tb_session_console_view(fixture->session);
    CHECK(review.state == TB_GDB_CONSOLE_REVIEW && review.inventory.installed == 1 &&
        review.qualification == TB_GDB_GUARD_QUALIFIED);
    tb_session_console_cancel(fixture->session);
    TbSymbolNativeContext_t context;
    CHECK(tb_session_symbol_native_context(fixture->session, &context) &&
        context.qualification == TB_GDB_GUARD_QUALIFIED && requests == before);
    TbNativeBreakView_t retained;
    CHECK(tb_break_native_view(model, 0, &retained) && retained.state == TB_NATIVE_BREAK_INSTALLED &&
        !strcmp(retained.backend, installed.backend));

    CHECK(tb_session_console_review(fixture->session, "show version"));
    review = tb_session_console_view(fixture->session);
    CHECK(tb_session_console_approve(fixture->session, review.identity));
    deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        CHECK(tb_session_symbol_native_context(fixture->session, &context));
        if (context.qualification == TB_GDB_GUARD_DISQUALIFIED)
            break;
    }
    CHECK(context.qualification == TB_GDB_GUARD_DISQUALIFIED);
    idle(fixture);
    CHECK(tb_break_native_view(model, 0, &retained) && retained.state == TB_NATIVE_BREAK_RETIRED);
    CHECK(tb_break_count(model) == 1);
    CHECK(tb_symbol_browser_bind_native(fixture->browser, 0, fact) == TB_SYMBOL_UNSUPPORTED);
    CHECK(tb_break_native_forget(model, set));
    tb_symbol_prepared_release(fact);
    puts("PASS actual Console decline preserves ownership; approval retires only owned breakpoints and disqualifies");
}


static void inspect(Fixture_t *fixture)
{
    TbVariables_t *variables = tb_session_variables(fixture->session);
    tb_variables_native_adapter(variables, tb_symbol_native_watch_adapter(fixture->browser));
    TbSymbolPreparedFact_t *fact = prepare(fixture, "native_scalar_enum", TB_SYMBOL_PREPARE_WATCH);
    unsigned before = requests;
    CHECK(tb_variables_native_watch(variables, fact, "deliberately not a C expression"));
    CHECK(requests == before);
    unavailable_read(fixture);
    bind_image(fixture, fact);
    TbNativeWatchView_t sample = read_watch(fixture, 0);
    CHECK(sample.raw_bytes == 4 && sample.raw[0] == 7 && !sample.raw[1] && !sample.raw[2] && !sample.raw[3]);

    TbSymbolPreparedView_t selection;
    CHECK(tb_symbol_prepared_view(fact, &selection));
    TbSymbolNativeResolved_t old;
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &old));
    bind_image(fixture, fact);
    TbSymbolNativeResolved_t renewed;
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &renewed));
    CHECK(renewed.binding.receipt == old.binding.receipt && renewed.representation == old.representation);

    CHECK(tb_symbol_browser_bind_native(fixture->browser, 0, fact) == TB_SYMBOL_SUCCESS);
    tb_symbol_browser_cancel(fixture->browser, 0);
    uint64_t cancelled = tb_gdb_now_ms() + 5000;
    while (tb_symbol_browser_bind_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING &&
           tb_gdb_now_ms() < cancelled)
        pump(fixture);
    CHECK(tb_symbol_browser_bind_outcome(fixture->browser, 0) == TB_SYMBOL_CANCELLED);
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &renewed) && renewed.binding.receipt == old.binding.receipt);
    size_t limit = fixture->frontend.limit;
    fixture->frontend.limit = fixture->frontend.used;
    TbSymbolOutcome_e exhausted = tb_symbol_browser_bind_native(fixture->browser, 0, fact);
    fixture->frontend.limit = limit;
    CHECK(exhausted == TB_SYMBOL_RESOURCE_FAILURE);
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &renewed) && renewed.binding.receipt == old.binding.receipt);

    tb_symbol_helper_close(fixture->helper);
    uint64_t restarted = tb_gdb_now_ms() + 5000;
    while (tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_STOPPING &&
           tb_gdb_now_ms() < restarted)
        pump(fixture);
    CHECK(tb_symbol_browser_restart(fixture->browser));
    restarted = tb_gdb_now_ms() + 5000;
    while (tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_READY && tb_gdb_now_ms() < restarted)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &renewed) && renewed.binding.receipt == old.binding.receipt);

    uint64_t stop = old.current.generation.stop;
    CHECK(tb_session_step(fixture->session, TB_STEP_OVER, true));
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline &&
           tb_context_snapshot(tb_session_context(fixture->session))->generation.stop <= stop)
        pump(fixture);
    idle(fixture);
    CHECK(!tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &renewed));
    unavailable_read(fixture);
    bind_image(fixture, fact);
    CHECK(tb_symbol_native_profiles_resolve(tb_symbol_browser_native_profiles(fixture->browser),
        &selection, &renewed));
    CHECK(renewed.binding.receipt == old.binding.receipt && renewed.representation == old.representation);
    (void)read_watch(fixture, 0);
    edit_watch(fixture, "-1");
    sample = read_watch(fixture, 0);
    CHECK(sample.verified && sample.raw[0] == 0xff && sample.raw[1] == 0xff &&
          sample.raw[2] == 0xff && sample.raw[3] == 0xff);
    tb_symbol_prepared_release(fact);
    CHECK(tb_variables_remove(variables, 0));
    puts("PASS actual GDB native Watch, metadata-only binding, exact reads and stable renewed receipt");
}


static void close_fixture(Fixture_t *fixture)
{
    tb_session_close(fixture->session);
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    while (tb_session_active(fixture->session) && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(!tb_session_active(fixture->session));
    tb_symbol_browser_shutdown(fixture->browser);
    bool destroyed = false;
    deadline = tb_gdb_now_ms() + 10000;
    while (!destroyed && tb_gdb_now_ms() < deadline) {
        pump(fixture);
        destroyed = tb_symbol_browser_destroy(fixture->browser);
    }
    CHECK(destroyed);
    fixture->browser = NULL;
    CHECK(tb_symbol_artifacts_destroy(fixture->artifacts));
    tb_symbol_helper_close(fixture->helper);
    deadline = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < deadline && !tb_symbol_helper_destroy(fixture->helper)) {
        tb_symbol_helper_pump(fixture->helper, NULL, NULL);
        (void)poll(NULL, 0, 1);
    }
    CHECK(!fixture->frontend.used);
    CHECK(tb_session_destroy(fixture->session));
}


static void running_retirement(const char *path)
{
    Fixture_t fixture = {0};
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    CHECK(tb_symbol_budget_init(&fixture.frontend, config.frontend_bytes));
    fixture.helper = tb_symbol_helper_create(&config, &fixture.frontend);
    fixture.artifacts = tb_symbol_artifacts_create(256 * 1024 * 1024,
        1024 * 1024 * 1024, &fixture.ids, &fixture.frontend);
    CHECK(fixture.helper && fixture.artifacts);
    fixture.browser = tb_symbol_browser_create(fixture.helper, fixture.artifacts,
        &fixture.frontend, 256 * 1024 * 1024);
    CHECK(fixture.browser);
    start(&fixture, path);
    open_artifact(&fixture, path);
    TbSymbolPreparedFact_t *fact = prepare(&fixture, "main", TB_SYMBOL_PREPARE_BREAKPOINT);
    bind_image(&fixture, fact);
    TbBreakpoints_t *model = tb_session_breakpoints(fixture.session);
    tb_break_native_adapter(model, tb_symbol_native_break_adapter(fixture.browser));
    uint64_t set = 0;
    CHECK(tb_break_native_add(model, (TbNativeBreakRequest_t) {
        .facts = &fact,
        .count = 1
    }, &set));
    uint64_t deadline = tb_gdb_now_ms() + 10000;
    TbNativeBreakView_t view = {0};
    while (tb_gdb_now_ms() < deadline) {
        pump(&fixture);
        if (tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED)
            break;
    }
    CHECK(view.state == TB_NATIVE_BREAK_INSTALLED);
    idle(&fixture);
    CHECK(tb_session_continue(fixture.session));
    deadline = tb_gdb_now_ms() + 5000;
    while (tb_gdb_now_ms() < deadline && tb_session_state(fixture.session) != TB_SESSION_RUNNING)
        pump(&fixture);
    CHECK(tb_session_state(fixture.session) == TB_SESSION_RUNNING);
    unsigned before = requests;
    CHECK(tb_session_console_review(fixture.session, "show version"));
    TbGdbConsoleView_t review = tb_session_console_view(fixture.session);
    CHECK(review.inventory.installed == 1 && !tb_session_console_approve(fixture.session, review.identity));
    CHECK(requests == before && tb_session_state(fixture.session) == TB_SESSION_RUNNING);
    tb_session_console_cancel(fixture.session);
    CHECK(tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_INSTALLED);
    TbSymbolNativeContext_t context;
    CHECK(tb_session_symbol_native_context(fixture.session, &context) && !context.current.stopped &&
        context.qualification == TB_GDB_GUARD_QUALIFIED);

    CHECK(tb_session_pause(fixture.session));
    idle(&fixture);
    CHECK(tb_session_console_review(fixture.session, "show version"));
    review = tb_session_console_view(fixture.session);
    CHECK(tb_session_console_approve(fixture.session, review.identity));
    deadline = tb_gdb_now_ms() + 10000;
    while (tb_gdb_now_ms() < deadline) {
        pump(&fixture);
        CHECK(tb_session_symbol_native_context(fixture.session, &context));
        if (context.qualification == TB_GDB_GUARD_DISQUALIFIED)
            break;
    }
    CHECK(context.qualification == TB_GDB_GUARD_DISQUALIFIED);
    idle(&fixture);
    CHECK(tb_break_native_view(model, 0, &view) && view.state == TB_NATIVE_BREAK_RETIRED);
    CHECK(tb_break_count(model) == 1 && tb_break_native_forget(model, set));
    tb_symbol_prepared_release(fact);
    close_fixture(&fixture);
    puts("PASS running Console retirement refused without interrupt; explicit Pause/review retires only owned set");
}


int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--symbol-worker"))
        return tb_symbol_worker_main(3);
    CHECK(argc == 4);
    char *path = realpath(argv[1], NULL);
    CHECK(path);
    Fixture_t fixture = {0};
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    CHECK(tb_symbol_budget_init(&fixture.frontend, config.frontend_bytes));
    fixture.helper = tb_symbol_helper_create(&config, &fixture.frontend);
    fixture.artifacts = tb_symbol_artifacts_create(256 * 1024 * 1024,
        1024 * 1024 * 1024, &fixture.ids, &fixture.frontend);
    CHECK(fixture.helper && fixture.artifacts);
    fixture.browser = tb_symbol_browser_create(fixture.helper, fixture.artifacts,
        &fixture.frontend, 256 * 1024 * 1024);
    CHECK(fixture.browser);
    start(&fixture, path);
    open_artifact(&fixture, path);
    inspect(&fixture);
    scalars(&fixture);
    memory(&fixture);
    breakpoint(&fixture);
    compiled_source(&fixture);
    source_run_to(&fixture);
    source_boundaries(&fixture, argv[2]);
    disassembly(&fixture);
    close_bound_context(&fixture, path);
    console(&fixture);
    close_fixture(&fixture);
    free(path);
    running_retirement(argv[3]);
    return 0;
}
