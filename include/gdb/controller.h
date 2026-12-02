#ifndef THE_BUGGER_GDB_CONTROLLER_H
#define THE_BUGGER_GDB_CONTROLLER_H

#include "gdb/mi.h"
#include <poll.h>
#include <stdint.h>
#include <sys/types.h>

enum {
    TB_GDB_MAX_PENDING         = 64,
    TB_GDB_MAX_COMMAND         = 16384,
    TB_GDB_IO_BUDGET           = 16384,
    TB_GDB_RETIRED_RESULTS     = 128,
    TB_GDB_RESULT_RETENTION_MS = 60000
};

typedef struct tb_gdb TbGdb_t;

typedef enum {
    TB_GDB_DISCONNECTED,
    TB_GDB_STARTING,
    TB_GDB_READY,
    TB_GDB_RUNNING,
    TB_GDB_STOPPED,
    TB_GDB_EXITED,
    TB_GDB_CLOSING
} TbGdbState_e;

typedef enum {
    TB_GDB_SESSION,
    TB_GDB_STOP,
    TB_GDB_CONTEXT
} TbGdbScope_e;

typedef struct {
    uint64_t session;
    uint64_t stop;
    uint64_t context;
} TbGdbGeneration_t;

typedef enum {
    TB_GDB_STATE,
    TB_GDB_RECORD,
    TB_GDB_REPLY,
    TB_GDB_STALE,
    TB_GDB_TIMEOUT,
    TB_GDB_CANCELLED,
    TB_GDB_DIAGNOSTIC,
    TB_GDB_STDERR,
    TB_GDB_CHILD_EXIT,
    TB_GDB_RECONCILED,
    TB_GDB_REJECTED
} TbGdbEventKind_e;

typedef struct {
    TbGdbEventKind_e    kind;
    uint64_t            token;
    uint64_t            cookie;
    TbGdbGeneration_t   generation; /* Request origin for completion events. */
    const TbMiRecord_t *record;
    const char         *text;
    size_t              length;
    int                 status; /* errno for diagnostic; wait status for exit. */
} TbGdbEvent_t;

/* Events and all their pointers are borrowed for the callback only. Do not
 * mutate/reenter/destroy the controller from its callback. No global handlers. */
typedef void (*tb_gdb_emit_fn)(void *context, const TbGdbEvent_t *event);
TbGdb_t *tb_gdb_create(tb_gdb_emit_fn emit, void *context);

/* Destroy only after disconnected: returns false while an owned child exists.
 * First close and pump until disconnected; never abandon a live child. */
bool tb_gdb_destroy(TbGdb_t *gdb);

/* Spawn executable literally via argv, with no shell or target arguments.
 * Adds --quiet --nx --interpreter=mi3. Startup-only MI2 fallback requires an
 * explicit unrecognized-mi3 diagnostic before any prompt/command. */
bool tb_gdb_start(TbGdb_t *gdb, const char *executable, unsigned startup_ms);

/* Internal command API: operation is -lowercase-with-hyphens. Arguments are
 * C-string quoted when not plain ASCII tokens. GDB's CLI-derived -gdb-set/-gdb-show
 * commands use a restricted setting name and literal tails without CR/LF.
 * No raw command/record injection; environment assignments remain literal.
 * Deadline starts at enqueue. STOP/CONTEXT requests require a stopped target.
 * A true return owns the copied arguments and yields one completion event
 * (REPLY/STALE/TIMEOUT/CANCELLED). cookie is opaque caller identity. */
bool tb_gdb_request(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
                    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token);

/* Explicitly eligible bounded metadata results only: Source file catalog and
 * disassembly. A completely valid oversized done/error yields REJECTED with
 * EOVERFLOW and no record, preserving the channel. All unsafe rejection cases
 * remain fatal. Admission reserves retained correlation capacity; saturation
 * rejects without enqueueing. Normal requests do not acquire this permission. */
bool tb_gdb_request_rejectable(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token);

/* Optional consumer guard for separately authorized native actions. Checked
 * before admission and immediately before the first command byte is written.
 * False at transmission yields STALE without transmitting a prefix. A partially
 * written command remains indivisible; its eventual result still needs normal
 * generation/integrity validation. Guard and context are borrowed unchanged
 * through the matching completion callback. No reentry, mutation or I/O in guard. */
typedef bool (*tb_gdb_dispatch_guard_fn)(void *context);
bool tb_gdb_request_guarded(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token,
    tb_gdb_dispatch_guard_fn guard, void *guard_context);

/* The same final guard with D04's narrowly eligible result-rejection envelope. */
bool tb_gdb_request_rejectable_guarded(TbGdb_t *gdb, const char *operation,
    const char *const args[], size_t count, TbGdbScope_e scope, uint64_t cookie,
    unsigned timeout_ms, uint64_t *token, tb_gdb_dispatch_guard_fn guard, void *guard_context);

/* Reserve an idle connection for one owner of an untagged stream transaction.
 * Other public requests fail without enqueueing until that owner releases it.
 * Acquire/release outside callbacks; shutdown and a new session remain usable. */
bool tb_gdb_reserve(TbGdb_t *gdb, uint64_t cookie);
void tb_gdb_release(TbGdb_t *gdb, uint64_t cookie);
void tb_gdb_context_changed(TbGdb_t *gdb);

/* Explicit monitor actions may change registers without an MI stop event.
 * Verify through structured thread state; emits RECONCILED only on proof. */
bool tb_gdb_verify_stop(TbGdb_t *gdb);

/* Nonblocking close: command-input EOF, then TERM/KILL deadlines and reap.
 * Only the still-owned child PID is ever signalled. No process group signals. */
void tb_gdb_close(TbGdb_t *gdb);

/* Stop only the owned local debugger immediately, without allowing GDB quit
 * handlers to kill a remote inferior after an unconfirmed disconnect. */
void tb_gdb_abort(TbGdb_t *gdb);

/* At most budget bytes per pipe per pump; waits at most 25 ms, or an earlier
 * deadline. Expose the same fds/timeout to a caller's larger poll loop; after
 * poll call pump(gdb, 0). EINTR returns promptly for caller signal handling. */
void tb_gdb_pump(TbGdb_t *gdb, int wait_ms);
size_t tb_gdb_pollfds(const TbGdb_t *gdb, struct pollfd fds[3]);
int tb_gdb_timeout(const TbGdb_t *gdb, int maximum_ms);
TbGdbState_e tb_gdb_state(const TbGdb_t *gdb);
TbGdbGeneration_t tb_gdb_generation(const TbGdb_t *gdb);
pid_t tb_gdb_pid(const TbGdb_t *gdb);
int tb_gdb_mi_version(const TbGdb_t *gdb);
size_t tb_gdb_pending(const TbGdb_t *gdb);
uint64_t tb_gdb_now_ms(void);

typedef enum {
    TB_GDB_CLI_NONE,
    TB_GDB_CLI_SOURCE_SET,
    TB_GDB_CLI_SOURCE_CLEAR,
    TB_GDB_CLI_HALT,
    TB_GDB_CLI_RESUME,
    TB_GDB_CLI_RESET_HALT,
    TB_GDB_CLI_FLUSH_REGISTERS,
    TB_GDB_CLI_KILL,
    TB_GDB_CLI_MMIO_READ,
    TB_GDB_CLI_ARBITRARY
} TbGdbCliKind_e;

typedef struct {
    TbGdbCliKind_e kind;
    const char    *first;
    const char    *second;
    uint64_t       address;
    unsigned       width;
} TbGdbCliCommand_t;

/* Narrow builders, not an internal/raw CLI escape hatch. first/second are
 * source prefixes or the validated MMIO request ID/target respectively. Their
 * enclosing consumer still owns authorization and context. Generic interpreter
 * execution is rejected; arbitrary CLI uses the exact review transaction below. */
bool tb_gdb_cli_request(TbGdb_t *gdb, TbGdbCliCommand_t command, TbGdbScope_e scope, uint64_t cookie,
                        unsigned timeout_ms, uint64_t *token);

typedef enum { TB_GDB_GUARD_QUALIFIED, TB_GDB_GUARD_SUSPENDED, TB_GDB_GUARD_DISQUALIFIED } TbGdbGuardState_e;

typedef struct {
    uint64_t revision;
    size_t   installed;
    size_t   pending;
    bool     uncertain;
    bool     fenced;
} TbGdbGuardInventory_t;

/* One exact native-installation owner per process. begin atomically fences the
 * reviewed revision and starts only its proven retirement; no implicit stop or
 * resume. view is pure. Hooks and their owner outlive every transaction. */
typedef TbGdbGuardInventory_t (*tb_gdb_guard_view_fn)(void *context);
typedef bool (*tb_gdb_guard_begin_fn)(void *context, uint64_t revision);
typedef bool (*tb_gdb_guard_dispatch_fn)(void *context);

typedef struct {
    tb_gdb_guard_view_fn     view;
    tb_gdb_guard_begin_fn    begin;
    tb_gdb_guard_dispatch_fn dispatch;
    void                    *context;
} TbGdbGuardHooks_t;

typedef enum {
    TB_GDB_CONSOLE_NONE,
    TB_GDB_CONSOLE_REVIEW,
    TB_GDB_CONSOLE_STALE,
    TB_GDB_CONSOLE_RETIRING,
    TB_GDB_CONSOLE_AUTHORIZED,
    TB_GDB_CONSOLE_FAILED
} TbGdbConsoleState_e;

typedef struct {
    TbGdbConsoleState_e   state;
    TbGdbGuardState_e     qualification;
    TbGdbGuardInventory_t inventory;
    uint64_t              identity;
    const char           *command;
    const char           *reason;
} TbGdbConsoleView_t;

bool tb_gdb_guard_hooks(TbGdb_t *gdb, TbGdbGuardHooks_t hooks);
bool tb_gdb_guard_unhook(TbGdb_t *gdb, void *context);
void tb_gdb_guard_configured(TbGdb_t *gdb);
TbGdbGuardState_e tb_gdb_guard_state(const TbGdb_t *gdb);
void tb_gdb_guard_suspend(TbGdb_t *gdb);
bool tb_gdb_guard_reconciled(TbGdb_t *gdb);
bool tb_gdb_console_review(TbGdb_t *gdb, const char *command);
TbGdbConsoleView_t tb_gdb_console_view(const TbGdb_t *gdb);
bool tb_gdb_console_approve(TbGdb_t *gdb, uint64_t identity);
void tb_gdb_console_advance(TbGdb_t *gdb);
void tb_gdb_console_cancel(TbGdb_t *gdb);
/* Authorization permanently disqualifies before enqueue, even if enqueue or
 * later execution fails. Send consumes one exact authorized transaction. */
bool tb_gdb_console_send(TbGdb_t *gdb, uint64_t identity, uint64_t cookie, unsigned timeout_ms,
                         uint64_t *token);

#endif // THE_BUGGER_GDB_CONTROLLER_H
