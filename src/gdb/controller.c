/* Linux pipe2 and atomic close-on-exec descriptors. */
#define _GNU_SOURCE /* NOLINT(bugprone-reserved-identifier) */
#include "gdb/controller.h"

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

typedef struct {
    char                     *wire;
    size_t                    length;
    size_t                    written;
    uint64_t                  token;
    uint64_t                  cookie;
    uint64_t                  deadline;
    TbGdbGeneration_t         generation;
    TbGdbScope_e              scope;
    bool                      setup;
    bool                      state_query;
    bool                      require_frame;
    tb_gdb_dispatch_guard_fn  guard;
    void                     *guard_context;
    TbGdbCliKind_e            cli;
    uint64_t                  cli_authorization;
    bool                      cli_required;
    bool                      execution;
    bool                      cli_stop;
} Request_t;

typedef struct {
    uint64_t token;
    uint64_t expires;
    bool     active;
    bool     pinned;
} RetiredResult_t;

struct tb_gdb {
    tb_gdb_emit_fn       emit;
    void                *context;
    TbGdbState_e         state;
    TbGdbGeneration_t    generation;
    pid_t                pid;
    int                  input;
    int                  output;
    int                  error;
    int                  version;
    int                  shutdown_stage;
    uint64_t             next_token;
    uint64_t             startup_deadline;
    uint64_t             shutdown_deadline;
    uint64_t             drain_deadline;
    char                *executable;
    char                 startup_error[1024];
    size_t               startup_error_length;
    bool                 prompted;
    bool                 closing;
    bool                 protocol_failed;
    unsigned             startup_ms;
    unsigned             setup_left;
    uint64_t             resume_token;
    uint64_t             resume_stop;
    uint64_t             reserved_cookie;
    bool                 reconcile_pending;
    bool                 reconcile_stopped;
    TbMiParser_t         parser;
    Request_t            requests[TB_GDB_MAX_PENDING];
    RetiredResult_t      results[TB_GDB_RETIRED_RESULTS];
    TbGdbGuardHooks_t    guard_hooks;
    TbGdbGuardState_e    qualification;
    bool                 guard_configured;
    TbGdbConsoleState_e  console_state;
    TbGdbGeneration_t    console_generation;
    uint64_t             console_revision;
    uint64_t             console_identity;
    uint64_t             console_sequence;
    uint64_t             console_grant;
    char                 console_command[TB_GDB_MAX_COMMAND + 1];
    const char          *console_reason;
};

uint64_t tb_gdb_now_ms(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        abort();

    return (uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000;
}


static void event(TbGdb_t *gdb, TbGdbEventKind_e kind, const Request_t *request, const TbMiRecord_t *record,
                  const char *text, size_t length, int status)
{
    TbGdbEvent_t value = {
        .kind       = kind,
        .generation = gdb->generation,
        .record     = record,
        .text       = text,
        .length     = length,
        .status     = status
    };

    if (request != NULL) {
        value.token      = request->token;
        value.cookie     = request->cookie;
        value.generation = request->generation;
    }
    gdb->emit(gdb->context, &value);
}


static void diagnostic(TbGdb_t *gdb, const char *text, int error)
{
    event(gdb, TB_GDB_DIAGNOSTIC, NULL, NULL, text, strlen(text), error);
}


static void state_set(TbGdb_t *gdb, TbGdbState_e state)
{
    if (gdb->state == state)
        return;

    gdb->state = state;
    event(gdb, TB_GDB_STATE, NULL, NULL, NULL, 0, 0);
}


static void fd_close(int *fd)
{
    if (*fd >= 0) {
        (void)close(*fd);
        *fd = -1;
    }
}


static void complete(TbGdb_t *gdb, Request_t *request, TbGdbEventKind_e kind, const TbMiRecord_t *record)
{
    if (!request->setup && !request->state_query && kind != TB_GDB_REJECTED)
        event(gdb, kind, request, record, NULL, 0, 0);

    if (request->state_query && kind == TB_GDB_TIMEOUT)
        diagnostic(gdb, "Execution-state verification timed out; state remains unconfirmed.", ETIMEDOUT);

    for (size_t i = 0; i < TB_GDB_RETIRED_RESULTS; ++i) {
        RetiredResult_t *result = &gdb->results[i];
        if (result->token != request->token)
            continue;

        if (request->written == request->length) {
            result->active  = false;
            result->expires = tb_gdb_now_ms() + TB_GDB_RESULT_RETENTION_MS;
        } else if (!result->pinned) {
            memset(result, 0, sizeof(*result));
        }

        break;
    }

    free(request->wire);
    memset(request, 0, sizeof(*request));
}


static bool result_claim(void *context, uint64_t token)
{
    TbGdb_t *gdb = context;
    uint64_t now = tb_gdb_now_ms();

    for (size_t i = 0; i < TB_GDB_RETIRED_RESULTS; ++i) {
        RetiredResult_t *result = &gdb->results[i];
        if (result->token != token || result->pinned)
            continue;

        if (!result->active) {
            if (now >= result->expires)
                return false;

            result->pinned = true;
            return true;
        }
        for (size_t j = 0; j < TB_GDB_MAX_PENDING; ++j) {
            const Request_t *request = &gdb->requests[j];
            if (request->wire && request->token == token && request->written == request->length) {
                result->pinned = true;
                return true;
            }
        }
    }

    return false;
}


static void result_release(void *context, uint64_t token, bool rejected)
{
    TbGdb_t *gdb = context;

    if (rejected) {
        for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
            Request_t *request = &gdb->requests[i];

            if (request->wire && request->token == token) {
                if (tb_gdb_now_ms() >= request->deadline) {
                    complete(gdb, request, TB_GDB_TIMEOUT, NULL);
                    break;
                }

                if (!request->setup && !request->state_query) {
                    const char *text = "complete correlated MI result exceeds ordinary limits";
                    event(gdb, TB_GDB_REJECTED, request, NULL, text, strlen(text), EOVERFLOW);
                }

                complete(gdb, request, TB_GDB_REJECTED, NULL);
                break;
            }
        }
    }

    for (size_t i = 0; i < TB_GDB_RETIRED_RESULTS; ++i) {
        if (gdb->results[i].token == token) {
            /* A complete validated frame consumes its proof. Retention is
             * needed for unresolved replies, not a rate limit on completed
             * requests. Duplicate frames acquire no recovery permission. */
            memset(&gdb->results[i], 0, sizeof(gdb->results[i]));
            break;
        }
    }
}


static uint64_t result_clock(void *context)
{
    (void)context;
    return tb_gdb_now_ms();
}


static void result_parser(TbGdb_t *gdb)
{
    (void)tb_mi_parser_recovery(&gdb->parser, (TbMiRecovery_t) {
        .claim   = result_claim,
        .release = result_release,
        .clock   = result_clock,
        .context = gdb
    });
}


static void cancel_all(TbGdb_t *gdb)
{
    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
        if (gdb->requests[i].wire != NULL)
            complete(gdb, &gdb->requests[i], TB_GDB_CANCELLED, NULL);
    }
}


static void shutting_down(TbGdb_t *gdb, bool immediate)
{
    gdb->closing = true;

    state_set(gdb, TB_GDB_CLOSING);
    cancel_all(gdb);
    fd_close(&gdb->input);

    gdb->shutdown_deadline = tb_gdb_now_ms() + (immediate ? 0 : 300);
}


static void broken(TbGdb_t *gdb, const char *text, int error)
{
    if (gdb->closing)
        return;

    diagnostic(gdb, text, error);
    shutting_down(gdb, true);
}


TbGdb_t *tb_gdb_create(tb_gdb_emit_fn emit, void *context)
{
    if (emit == NULL)
        return NULL;

    TbGdb_t *gdb = calloc(1, sizeof(*gdb));
    if (gdb != NULL) {
        gdb->emit    = emit;
        gdb->context = context;
        gdb->input   = gdb->output = gdb->error = -1;
    }

    return gdb;
}


bool tb_gdb_destroy(TbGdb_t *gdb)
{
    if (gdb == NULL)
        return true;

    if (gdb->pid != 0 || gdb->state != TB_GDB_DISCONNECTED)
        return false;

    cancel_all(gdb);
    fd_close(&gdb->input);
    fd_close(&gdb->output);
    fd_close(&gdb->error);
    tb_mi_parser_destroy(&gdb->parser);
    free(gdb->executable);
    free(gdb);

    return true;
}


/* Keep all pipe endpoints above stdio, even if the host closed stdin/out/err. */
static bool lift(int fds[2])
{
    for (size_t i = 0; i < 2; ++i) {
        if (fds[i] < 3) {
            int moved = fcntl(fds[i], F_DUPFD_CLOEXEC, 3);

            if (moved < 0)
                return false;

            (void)close(fds[i]);
            fds[i] = moved;
        }
    }

    return true;
}


static bool spawn_peer(TbGdb_t *gdb)
{
    int in[2]   = {-1, -1}, out[2] = {-1, -1}, err[2] = {-1, -1};
    int failure = 0;

    if (pipe2(in, O_CLOEXEC) != 0 || pipe2(out, O_CLOEXEC) != 0 || pipe2(err, O_CLOEXEC) != 0 || !lift(in) ||
        !lift(out) || !lift(err)) {
        failure = errno;
    }

    int all[] = {in[0], in[1], out[0], out[1], err[0], err[1]};

    posix_spawn_file_actions_t actions;
    posix_spawnattr_t          attr;

    bool actions_ok = false, attr_ok = false;

    if (failure == 0) {
        failure    = posix_spawn_file_actions_init(&actions);
        actions_ok = failure == 0;
    }

    if (failure == 0) {
        failure = posix_spawnattr_init(&attr);
        attr_ok = failure == 0;
    }

    if (failure == 0)
        failure = posix_spawn_file_actions_adddup2(&actions, in[0], 0);

    if (failure == 0)
        failure = posix_spawn_file_actions_adddup2(&actions, out[1], 1);

    if (failure == 0)
        failure = posix_spawn_file_actions_adddup2(&actions, err[1], 2);

    /* After installing stdio, isolate the child from every inherited endpoint,
     * including descriptors opened by the process that launched this frontend. */
    if (failure == 0)
        failure = posix_spawn_file_actions_addclosefrom_np(&actions, 3);

    sigset_t empty, defaults;
    (void)sigemptyset(&empty);
    (void)sigemptyset(&defaults);
    (void)sigaddset(&defaults, SIGPIPE);
    (void)sigaddset(&defaults, SIGINT);
    (void)sigaddset(&defaults, SIGTERM);
    (void)sigaddset(&defaults, SIGHUP);

    if (failure == 0)
        failure = posix_spawnattr_setsigmask(&attr, &empty);

    if (failure == 0)
        failure = posix_spawnattr_setsigdefault(&attr, &defaults);

    if (failure == 0)
        failure = posix_spawnattr_setpgroup(&attr, 0);

    if (failure == 0) {
        failure = posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF |
                                                      POSIX_SPAWN_SETPGROUP);
    }

    char *const argv[] = {gdb->executable, "--quiet", "--nx",
                             gdb->version == 3 ? "--interpreter=mi3" : "--interpreter=mi2", NULL};

    int parents[] = {in[1], out[0], err[0]};

    for (size_t i = 0; failure == 0 && i < 3; ++i) {
        int flags = fcntl(parents[i], F_GETFL);
        if (flags < 0 || fcntl(parents[i], F_SETFL, (int)((unsigned)flags | (unsigned)O_NONBLOCK)) < 0)
            failure = errno;
    }
    if (failure == 0) {
        failure = posix_spawnp(&gdb->pid, gdb->executable, &actions, &attr, argv, environ);
        if (failure != 0)
            gdb->pid = 0;
    }

    if (actions_ok)
        (void)posix_spawn_file_actions_destroy(&actions);
    if (attr_ok)
        (void)posix_spawnattr_destroy(&attr);

    if (failure == 0) {
        gdb->input  = in[1];
        gdb->output = out[0];
        gdb->error  = err[0];
        (void)close(in[0]);
        (void)close(out[1]);
        (void)close(err[1]);
    } else {
        for (size_t i = 0; i < sizeof(all) / sizeof(all[0]); ++i) {
            if (all[i] >= 0)
                (void)close(all[i]);
        }
        diagnostic(gdb, "cannot spawn debugger executable", failure);
        state_set(gdb, TB_GDB_DISCONNECTED);
    }

    return failure == 0;
}


bool tb_gdb_start(TbGdb_t *gdb, const char *executable, unsigned startup_ms)
{
    if (gdb == NULL || executable == NULL || executable[0] == '\0' || startup_ms == 0 ||
        gdb->state != TB_GDB_DISCONNECTED) {
        return false;
    }

    char *copy = strdup(executable);
    if (copy == NULL) {
        diagnostic(gdb, "out of memory copying debugger path", ENOMEM);
        return false;
    }
    free(gdb->executable);
    gdb->executable = copy;
    tb_mi_parser_destroy(&gdb->parser);
    memset(gdb->results, 0, sizeof(gdb->results));
    result_parser(gdb);

    ++gdb->generation.session;
    gdb->generation.stop = gdb->generation.context = 0;
    gdb->next_token      = 0;
    gdb->version         = 3;
    gdb->reserved_cookie = 0;
    gdb->qualification = TB_GDB_GUARD_SUSPENDED;
    gdb->guard_configured = false;
    gdb->console_state = TB_GDB_CONSOLE_NONE;
    gdb->console_identity = gdb->console_grant = 0;
    gdb->console_command[0] = 0;
    gdb->console_reason = "";

    gdb->startup_ms       = startup_ms;
    gdb->startup_deadline = tb_gdb_now_ms() + startup_ms;

    gdb->prompted          = gdb->closing = gdb->protocol_failed = false;
    gdb->resume_token      = gdb->resume_stop = 0;
    gdb->reconcile_pending = gdb->reconcile_stopped = false;
    gdb->setup_left        = 0;
    gdb->shutdown_stage    = 0;

    gdb->startup_error_length = 0;
    gdb->startup_error[0]     = '\0';

    state_set(gdb, TB_GDB_STARTING);

    return spawn_peer(gdb);
}


static bool operation_valid(const char *operation)
{
    if (operation == NULL || operation[0] != '-' || operation[1] == '\0')
        return false;

    for (size_t i = 1; operation[i] != '\0'; ++i) {
        if ((operation[i] < 'a' || operation[i] > 'z') && operation[i] != '-')
            return false;

        if (i > 128)
            return false;
    }

    return true;
}


static bool execution_operation(const char *operation)
{
    static const char *const operations[] = {"-exec-run",
                                             "-exec-continue",
                                             "-exec-step",
                                             "-exec-next",
                                             "-exec-finish",
                                             "-exec-until",
                                             "-exec-jump",
                                             "-exec-return",
                                             "-exec-step-instruction",
                                             "-exec-next-instruction"};
    for (size_t i = 0; i < sizeof(operations) / sizeof(*operations); ++i) {
        if (strcmp(operation, operations[i]) == 0)
            return true;
    }

    return false;
}


static bool execution_allowed(TbGdb_t *gdb)
{
    if (!gdb->guard_hooks.view)
        return true;

    TbGdbGuardInventory_t inventory = gdb->guard_hooks.view(gdb->guard_hooks.context);
    if (!inventory.installed && !inventory.pending && !inventory.uncertain)
        return true;

    return gdb->guard_hooks.dispatch && gdb->guard_hooks.dispatch(gdb->guard_hooks.context);
}


static bool enqueue(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
                    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token, bool setup)
{
    if (!operation_valid(operation) || count > 128 || (count != 0 && args == NULL) || timeout_ms == 0 ||
        scope < TB_GDB_SESSION || scope > TB_GDB_CONTEXT || gdb->next_token == UINT64_MAX) {
        return false;
    }

    Request_t *request = NULL;
    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
        if (gdb->requests[i].wire == NULL) {
            request = &gdb->requests[i];
            break;
        }
    }
    if (request == NULL) {
        diagnostic(gdb, "debugger request queue is full", ENOBUFS);
        return false;
    }

    char *wire = malloc(TB_GDB_MAX_COMMAND + 1);
    if (wire == NULL) {
        diagnostic(gdb, "out of memory queuing command", ENOMEM);
        return false;
    }

    uint64_t next   = gdb->next_token + 1;
    int      prefix = snprintf(wire, TB_GDB_MAX_COMMAND + 1, "%" PRIu64 "%s", next, operation);
    size_t   length = (size_t)prefix;
    bool     valid  = prefix > 0 && length < TB_GDB_MAX_COMMAND;

    /* GDB's set/show MI commands consume a CLI-style raw argument tail.
     * Quoting the setting name can return ^done without changing anything.
     * Setting names are restricted; tail bytes cannot introduce a new record.
     * Environment assignment values are literal, including spaces/quotes. */
    bool setting = strcmp(operation, "-gdb-set") == 0 || strcmp(operation, "-gdb-show") == 0;
    if (setting && (count == 0 || args[0] == NULL || args[0][0] == '\0'))
        valid = false;
    for (size_t i = 0; valid && i < count; ++i) {
        if (args[i] == NULL || length + 3 >= TB_GDB_MAX_COMMAND) {
            valid = false;
            break;
        }
        if (setting) {
            wire[length++] = ' ';
            for (size_t j = 0; args[i][j] != '\0'; ++j) {
                unsigned char c = (unsigned char)args[i][j];
                bool name = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                            c == '-' || c == '_';
                if (c == '\r' || c == '\n' || (i == 0 && !name) || length + 1 >= TB_GDB_MAX_COMMAND) {
                    valid = false;
                    break;
                }
                wire[length++] = (char)c;
            }
            continue;
        }
        bool plain = args[i][0] != '\0';
        for (size_t j = 0; plain && args[i][j] != '\0'; ++j) {
            unsigned char c = (unsigned char)args[i][j];
            plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                              strchr("_./:=+-", (int)c) != NULL;
        }
        if (plain) {
            size_t bytes = strlen(args[i]);
            if (bytes + length + 2 >= TB_GDB_MAX_COMMAND) {
                valid = false;
                break;
            }
            wire[length++] = ' ';
            memcpy(wire + length, args[i], bytes);
            length += bytes;
            continue;
        }
        wire[length++] = ' ';
        wire[length++] = '"';

        const unsigned char *argument = (const unsigned char *)args[i];
        for (size_t j = 0; argument[j] != 0; ++j) {
            unsigned char c      = argument[j];
            size_t        needed = c == '"' || c == '\\' ? 2 : c < 32 || c >= 127 ? 4 : 1;
            if (length + needed + 2 >= TB_GDB_MAX_COMMAND) {
                valid = false;
                break;
            }
            if (needed == 4) {
                wire[length++] = '\\';
                wire[length++] = (char)('0' + c / 64);
                wire[length++] = (char)('0' + (c / 8) % 8);
                wire[length++] = (char)('0' + c % 8);
            } else {
                if (needed == 2)
                    wire[length++] = '\\';
                wire[length++]     = (char)c;
            }
        }
        if (valid)
            wire[length++] = '"';
    }
    if (!valid) {
        free(wire);
        diagnostic(gdb, "invalid or oversized MI command", EINVAL);
        return false;
    }

    wire[length++] = '\n';
    wire[length]   = '\0';

    *request = (Request_t) {
        .wire       = wire,
        .length     = length,
        .token      = next,
        .cookie     = cookie,
        .deadline   = tb_gdb_now_ms() + timeout_ms,
        .generation = gdb->generation,
        .scope      = scope,
        .setup      = setup,
        .cli_required = strcmp(operation, "-interpreter-exec") == 0,
        .execution = execution_operation(operation)
    };

    gdb->next_token = next;
    if (token != NULL)
        *token = next;

    return true;
}


static bool request_available(const TbGdb_t *gdb, TbGdbScope_e scope, uint64_t cookie)
{
    return gdb && !gdb->closing && gdb->state != TB_GDB_STARTING && gdb->state != TB_GDB_DISCONNECTED &&
           (!gdb->reserved_cookie || gdb->reserved_cookie == cookie) &&
           (scope == TB_GDB_SESSION || gdb->state == TB_GDB_STOPPED);
}


bool tb_gdb_request(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
                    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token)
{
    if (!request_available(gdb, scope, cookie) || !operation ||
        strcmp(operation, "-interpreter-exec") == 0 ||
        (execution_operation(operation) && !execution_allowed(gdb)))
        return false;

    return enqueue(gdb, operation, args, count, scope, cookie, timeout_ms, token, false);
}

bool tb_gdb_request_rejectable(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
    TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token)
{
    if (!gdb || !operation ||
        (strcmp(operation, "-file-list-exec-source-files") != 0 &&
         strcmp(operation, "-data-disassemble") != 0))
        return false;

    RetiredResult_t *slot = NULL;
    uint64_t now = tb_gdb_now_ms();
    for (size_t i = 0; i < TB_GDB_RETIRED_RESULTS; ++i) {
        RetiredResult_t *result = &gdb->results[i];
        if (!result->token || (!result->active && !result->pinned && now >= result->expires)) {
            slot = result;
            break;
        }
    }
    if (!slot) {
        diagnostic(gdb, "bounded result-correlation history is full", ENOBUFS);
        return false;
    }

    uint64_t admitted;
    if (!tb_gdb_request(gdb, operation, args, count, scope, cookie, timeout_ms, &admitted))
        return false;

    *slot = (RetiredResult_t) {
        .token  = admitted,
        .active = true
    };
    if (token)
        *token = admitted;

    return true;
}


static bool request_guarded(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
                            TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token,
                            tb_gdb_dispatch_guard_fn guard, void *guard_context, bool rejectable)
{
    if (!guard || !guard(guard_context))
        return false;

    uint64_t admitted;
    bool     accepted =
        rejectable
            ? tb_gdb_request_rejectable(gdb, operation, args, count, scope, cookie, timeout_ms, &admitted)
            : tb_gdb_request(gdb, operation, args, count, scope, cookie, timeout_ms, &admitted);
    if (!accepted)
        return false;

    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
        Request_t *request = &gdb->requests[i];
        if (request->wire && request->token == admitted) {
            request->guard         = guard;
            request->guard_context = guard_context;
            if (token)
                *token = admitted;
            return true;
        }
    }

    return false;
}


bool tb_gdb_request_guarded(TbGdb_t *gdb, const char *operation, const char *const args[], size_t count,
                            TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms, uint64_t *token,
                            tb_gdb_dispatch_guard_fn guard, void *guard_context)
{
    return request_guarded(gdb, operation, args, count, scope, cookie, timeout_ms, token, guard,
                           guard_context, false);
}


bool tb_gdb_request_rejectable_guarded(TbGdb_t *gdb, const char *operation, const char *const args[],
                                       size_t count, TbGdbScope_e scope, uint64_t cookie, unsigned timeout_ms,
                                       uint64_t *token, tb_gdb_dispatch_guard_fn guard, void *guard_context)
{
    return request_guarded(gdb, operation, args, count, scope, cookie, timeout_ms, token, guard,
                           guard_context, true);
}


bool tb_gdb_reserve(TbGdb_t *gdb, uint64_t cookie)
{
    if (!gdb || !cookie || gdb->closing || gdb->reserved_cookie || tb_gdb_pending(gdb) ||
        (gdb->state != TB_GDB_READY && gdb->state != TB_GDB_STOPPED)) {
        return false;
    }

    gdb->reserved_cookie = cookie;

    return true;
}


void tb_gdb_release(TbGdb_t *gdb, uint64_t cookie)
{
    if (gdb && cookie && gdb->reserved_cookie == cookie)
        gdb->reserved_cookie = 0;
}


static bool cli_quote(char *out, size_t capacity, const char *text)
{
    size_t bytes = text ? strnlen(text, 4096) : 0;
    if (!bytes || bytes >= 4096 || capacity < 3 || strchr(text, '\r') || strchr(text, '\n'))
        return false;

    size_t at = 0;
    out[at++] = '"';
    for (size_t i = 0; i < bytes; ++i) {
        if (at + 3 >= capacity)
            return false;
        if (text[i] == '"' || text[i] == '\\')
            out[at++] = '\\';
        out[at++] = text[i];
    }
    out[at++] = '"';
    out[at]   = 0;
    return true;
}


static bool cli_identifier(const char *text, bool target)
{
    size_t bytes = text ? strnlen(text, 64) : 0;
    if (!bytes || bytes >= 64)
        return false;

    for (size_t i = 0; i < bytes; ++i) {
        unsigned char c = (unsigned char)text[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
              c == '-' || (target && c == '.')))
            return false;
    }
    return true;
}


typedef struct {
    const char     *command;
    TbGdbCliKind_e  kind;
    TbGdbScope_e    scope;
    uint64_t        authorization;
    uint64_t        cookie;
    unsigned        timeout_ms;
} CliDispatch_t;

static bool cli_enqueue(TbGdb_t *gdb, CliDispatch_t dispatch, uint64_t *token)
{
    bool stopped = dispatch.kind != TB_GDB_CLI_ARBITRARY && dispatch.kind != TB_GDB_CLI_SOURCE_SET &&
                   dispatch.kind != TB_GDB_CLI_SOURCE_CLEAR;
    if (!request_available(gdb, dispatch.scope, dispatch.cookie) || (stopped && gdb->state != TB_GDB_STOPPED))
        return false;

    const char *args[] = {"console", dispatch.command};
    uint64_t    admitted;
    if (!enqueue(gdb, "-interpreter-exec", args, 2, dispatch.scope, dispatch.cookie, dispatch.timeout_ms,
        &admitted, false))
        return false;

    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
        Request_t *request = &gdb->requests[i];
        if (request->wire && request->token == admitted) {
            request->cli               = dispatch.kind;
            request->cli_stop          = stopped;
            request->cli_authorization = dispatch.authorization;
            if (token)
                *token = admitted;
            return true;
        }
    }
    return false;
}


bool tb_gdb_cli_request(TbGdb_t *gdb, TbGdbCliCommand_t command, TbGdbScope_e scope, uint64_t cookie,
                        unsigned timeout_ms, uint64_t *token)
{
    char text[TB_GDB_MAX_COMMAND + 1];
    int  bytes = -1;
    switch (command.kind) {
    case TB_GDB_CLI_SOURCE_SET: {
        char first[8195];
        char second[8195];
        if (!cli_quote(first, sizeof(first), command.first) ||
            !cli_quote(second, sizeof(second), command.second))
            return false;
        bytes = snprintf(text, sizeof(text), "set substitute-path %s %s", first, second);
        break;
    }
    case TB_GDB_CLI_SOURCE_CLEAR:
        bytes = snprintf(text, sizeof(text), "unset substitute-path");
        break;
    case TB_GDB_CLI_HALT:
        bytes = snprintf(text, sizeof(text), "monitor halt");
        break;
    case TB_GDB_CLI_RESUME:
        bytes = snprintf(text, sizeof(text), "monitor resume");
        break;
    case TB_GDB_CLI_RESET_HALT:
        bytes = snprintf(text, sizeof(text), "monitor reset halt");
        break;
    case TB_GDB_CLI_FLUSH_REGISTERS:
        bytes = snprintf(text, sizeof(text), "maintenance flush register-cache");
        break;
    case TB_GDB_CLI_KILL:
        bytes = snprintf(text, sizeof(text), "kill");
        break;
    case TB_GDB_CLI_MMIO_READ:
        if (scope != TB_GDB_CONTEXT || !cli_identifier(command.first, false) ||
            !cli_identifier(command.second, true) ||
            (command.width != 8 && command.width != 16 && command.width != 32))
            return false;
        bytes = snprintf(
            text, sizeof(text),
            "monitor apply {{id t a w} {if {[target current] ne $t} {error TB_TARGET_CHANGED}; "
            "set v [$t read_memory $a $w 1]; if {[llength $v] != 1} {error TB_BAD_COUNT}; "
            "if {[target current] ne $t} {error TB_TARGET_CHANGED}; "
            "format {TBM1|%%s|%%s|%%x|%%d|1|%%x|END} $id $t $a $w [lindex $v 0]}} %s %s 0x%" PRIx64 " %u",
            command.first, command.second, command.address, command.width);
        break;
    case TB_GDB_CLI_NONE:
    case TB_GDB_CLI_ARBITRARY:
        return false;
    }
    if (bytes < 0 || (size_t)bytes >= sizeof(text))
        return false;

    return cli_enqueue(gdb, (CliDispatch_t) {
        .command    = text,
        .kind       = command.kind,
        .scope      = scope,
        .cookie     = cookie,
        .timeout_ms = timeout_ms
    }, token);
}


static TbGdbGuardInventory_t guard_inventory(const TbGdb_t *gdb)
{
    return gdb->guard_hooks.view ? gdb->guard_hooks.view(gdb->guard_hooks.context)
                                 : (TbGdbGuardInventory_t) {0};
}


bool tb_gdb_guard_hooks(TbGdb_t *gdb, TbGdbGuardHooks_t hooks)
{
    if (!gdb || !hooks.view || !hooks.begin || gdb->guard_hooks.view ||
        gdb->console_state != TB_GDB_CONSOLE_NONE)
        return false;

    gdb->guard_hooks = hooks;
    return true;
}


bool tb_gdb_guard_unhook(TbGdb_t *gdb, void *context)
{
    if (!gdb || gdb->guard_hooks.context != context)
        return false;

    TbGdbGuardInventory_t inventory = guard_inventory(gdb);
    if (gdb->state != TB_GDB_DISCONNECTED &&
        (gdb->console_state != TB_GDB_CONSOLE_NONE || inventory.installed || inventory.pending ||
         inventory.uncertain))
        return false;

    memset(&gdb->guard_hooks, 0, sizeof(gdb->guard_hooks));
    return true;
}

void tb_gdb_guard_configured(TbGdb_t *gdb)
{
    if (!gdb || gdb->guard_configured || gdb->closing || gdb->state == TB_GDB_DISCONNECTED ||
        gdb->state == TB_GDB_STARTING)
        return;

    gdb->guard_configured = true;
    if (gdb->qualification != TB_GDB_GUARD_DISQUALIFIED)
        gdb->qualification = TB_GDB_GUARD_QUALIFIED;
}


TbGdbGuardState_e tb_gdb_guard_state(const TbGdb_t *gdb)
{
    if (!gdb)
        return TB_GDB_GUARD_SUSPENDED;
    if (gdb->qualification == TB_GDB_GUARD_DISQUALIFIED)
        return TB_GDB_GUARD_DISQUALIFIED;

    TbGdbGuardInventory_t inventory = guard_inventory(gdb);
    return !gdb->guard_configured || inventory.uncertain || inventory.fenced ? TB_GDB_GUARD_SUSPENDED
                                                                             : gdb->qualification;
}


void tb_gdb_guard_suspend(TbGdb_t *gdb)
{
    if (gdb && gdb->qualification != TB_GDB_GUARD_DISQUALIFIED)
        gdb->qualification = TB_GDB_GUARD_SUSPENDED;
}


bool tb_gdb_guard_reconciled(TbGdb_t *gdb)
{
    if (!gdb || !gdb->guard_configured || gdb->qualification == TB_GDB_GUARD_DISQUALIFIED ||
        gdb->console_state == TB_GDB_CONSOLE_RETIRING)
        return false;

    TbGdbGuardInventory_t inventory = guard_inventory(gdb);
    if (inventory.installed || inventory.pending || inventory.uncertain || inventory.fenced)
        return false;

    gdb->qualification = TB_GDB_GUARD_QUALIFIED;
    return true;
}

static bool console_current(const TbGdb_t *gdb)
{
    return !gdb->closing && gdb->state != TB_GDB_DISCONNECTED && gdb->guard_configured &&
           gdb->generation.session == gdb->console_generation.session &&
           gdb->generation.stop == gdb->console_generation.stop &&
           gdb->generation.context == gdb->console_generation.context;
}


bool tb_gdb_console_review(TbGdb_t *gdb, const char *command)
{
    size_t bytes = command ? strnlen(command, TB_GDB_MAX_COMMAND + 1) : 0;
    if (!gdb || !bytes || bytes > TB_GDB_MAX_COMMAND || strchr(command, '\r') || strchr(command, '\n') ||
        !gdb->guard_configured || gdb->closing || gdb->state == TB_GDB_DISCONNECTED ||
        gdb->state == TB_GDB_STARTING || gdb->console_state == TB_GDB_CONSOLE_RETIRING ||
        gdb->console_state == TB_GDB_CONSOLE_AUTHORIZED || gdb->console_sequence == UINT64_MAX)
        return false;

    TbGdbGuardInventory_t inventory = guard_inventory(gdb);
    memmove(gdb->console_command, command, bytes + 1);
    gdb->console_identity   = ++gdb->console_sequence;
    gdb->console_generation = gdb->generation;
    gdb->console_revision   = inventory.revision;
    gdb->console_state      = TB_GDB_CONSOLE_REVIEW;
    gdb->console_reason     = "Review the exact command and permanent process disqualification.";
    return true;
}


TbGdbConsoleView_t tb_gdb_console_view(const TbGdb_t *gdb)
{
    if (!gdb)
        return (TbGdbConsoleView_t) {0};

    TbGdbConsoleView_t view = {.state         = gdb->console_state,
                               .qualification = tb_gdb_guard_state(gdb),
                               .inventory     = guard_inventory(gdb),
                               .identity      = gdb->console_identity,
                               .command       = gdb->console_command,
                               .reason        = gdb->console_reason ? gdb->console_reason : ""};
    if (view.state == TB_GDB_CONSOLE_REVIEW &&
        (!console_current(gdb) || view.inventory.revision != gdb->console_revision)) {
        view.state  = TB_GDB_CONSOLE_STALE;
        view.reason = "Relevant state changed; refresh the review before approval.";
    }
    return view;
}


void tb_gdb_console_advance(TbGdb_t *gdb)
{
    if (!gdb || gdb->console_state != TB_GDB_CONSOLE_RETIRING)
        return;

    TbGdbGuardInventory_t inventory = guard_inventory(gdb);
    if (!console_current(gdb) || inventory.uncertain) {
        tb_gdb_guard_suspend(gdb);
        gdb->console_state  = TB_GDB_CONSOLE_FAILED;
        gdb->console_reason = "Retirement is uncertain or the context changed; no command authorized.";
        return;
    }
    if (inventory.installed || inventory.pending)
        return;

    gdb->qualification  = TB_GDB_GUARD_DISQUALIFIED;
    gdb->console_grant  = gdb->console_identity;
    gdb->console_state  = TB_GDB_CONSOLE_AUTHORIZED;
    gdb->console_reason = "Retirement confirmed; this GDB process is permanently disqualified.";
}


bool tb_gdb_console_approve(TbGdb_t *gdb, uint64_t identity)
{
    if (!gdb || !identity || identity != gdb->console_identity)
        return false;

    TbGdbConsoleView_t view = tb_gdb_console_view(gdb);
    if (view.state != TB_GDB_CONSOLE_REVIEW)
        return false;
    if (view.inventory.uncertain || (view.inventory.installed && gdb->state != TB_GDB_STOPPED)) {
        gdb->console_reason =
            view.inventory.uncertain
                ? "Resolve uncertain installation ownership or start a fresh session."
                : "Guarded retirement requires a stopped target; stop explicitly and refresh review.";
        return false;
    }
    if (gdb->guard_hooks.begin && !gdb->guard_hooks.begin(gdb->guard_hooks.context, gdb->console_revision)) {
        gdb->console_reason = "The reviewed installation set changed or cannot be safely retired.";
        return false;
    }

    tb_gdb_guard_suspend(gdb);
    gdb->console_state  = TB_GDB_CONSOLE_RETIRING;
    gdb->console_reason = "Retiring only proven owned guarded installations; command not transmitted.";
    tb_gdb_console_advance(gdb);
    return gdb->console_state == TB_GDB_CONSOLE_RETIRING || gdb->console_state == TB_GDB_CONSOLE_AUTHORIZED;
}


void tb_gdb_console_cancel(TbGdb_t *gdb)
{
    if (!gdb)
        return;

    gdb->console_state      = TB_GDB_CONSOLE_NONE;
    gdb->console_identity   = 0;
    gdb->console_command[0] = 0;
    gdb->console_reason     = "";
}


bool tb_gdb_console_send(TbGdb_t *gdb, uint64_t identity, uint64_t cookie, unsigned timeout_ms,
                         uint64_t *token)
{
    if (!gdb || !identity || identity != gdb->console_identity ||
        gdb->console_state != TB_GDB_CONSOLE_AUTHORIZED || !console_current(gdb) ||
        tb_gdb_guard_state(gdb) != TB_GDB_GUARD_DISQUALIFIED)
        return false;

    TbGdbGuardInventory_t inventory = guard_inventory(gdb);
    if (inventory.installed || inventory.pending || inventory.uncertain)
        return false;

    bool accepted = cli_enqueue(gdb, (CliDispatch_t) {
        .command       = gdb->console_command,
        .kind          = TB_GDB_CLI_ARBITRARY,
        .scope         = TB_GDB_SESSION,
        .authorization = identity,
        .cookie        = cookie,
        .timeout_ms    = timeout_ms
    }, token);
    tb_gdb_console_cancel(gdb);
    return accepted;
}


static bool obsolete(const TbGdb_t *gdb, const Request_t *request)
{
    return request->generation.session != gdb->generation.session ||
           (request->scope != TB_GDB_SESSION && request->generation.stop != gdb->generation.stop) ||
           (request->scope == TB_GDB_CONTEXT && request->generation.context != gdb->generation.context);
}


void tb_gdb_context_changed(TbGdb_t *gdb)
{
    if (gdb != NULL)
        ++gdb->generation.context;
}


bool tb_gdb_verify_stop(TbGdb_t *gdb)
{
    if (!gdb || gdb->closing || (gdb->state != TB_GDB_STOPPED && gdb->state != TB_GDB_RUNNING))
        return false;

    gdb->reconcile_pending = gdb->reconcile_stopped = true;

    return true;
}


static void execution_state(TbGdb_t *gdb, TbGdbState_e state)
{
    if (state != TB_GDB_RUNNING || gdb->state != state) {
        ++gdb->generation.stop;
        ++gdb->generation.context;
    }
    state_set(gdb, state);
}


static bool threads_stopped(const TbMiRecord_t *record)
{
    const TbMiValue_t *threads = tb_mi_find(record->results, "threads");
    if (!threads || threads->type != TB_MI_LIST || !threads->children)
        return false;

    for (const TbMiValue_t *item = threads->children; item; item = item->next) {
        const TbMiValue_t *state = tb_mi_find(item->children, "state");
        if (!state || state->type != TB_MI_STRING || state->string.length != 7 ||
            memcmp(state->string.data, "stopped", 7) != 0) {
            return false;
        }
    }

    return true;
}


static bool current_stop_frame(const TbMiRecord_t *record)
{
    const TbMiValue_t *current = tb_mi_find(record->results, "current-thread-id");
    const TbMiValue_t *threads = tb_mi_find(record->results, "threads");
    if (!current || current->type != TB_MI_STRING || !current->string.length || !threads)
        return false;

    for (const TbMiValue_t *item = threads->children; item; item = item->next) {
        const TbMiValue_t *id = tb_mi_find(item->children, "id");
        if (!id || id->type != TB_MI_STRING || id->string.length != current->string.length ||
            memcmp(id->string.data, current->string.data, id->string.length) != 0) {
            continue;
        }
        const TbMiValue_t *frame = tb_mi_find(item->children, "frame");
        const TbMiValue_t *address =
            frame && frame->type == TB_MI_TUPLE ? tb_mi_find(frame->children, "addr") : NULL;
        if (!address || address->type != TB_MI_STRING || address->string.length < 3 ||
            address->string.length > 18 || memcmp(address->string.data, "0x", 2) != 0) {
            return false;
        }
        for (size_t i = 2; i < address->string.length; ++i) {
            char c = address->string.data[i];
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
                return false;
        }
        return true;
    }

    return false;
}


static void parsed(void *context, TbMiRecord_t *record, const TbMiError_t *error)
{
    TbGdb_t *gdb = context;
    if (error != NULL) {
        gdb->protocol_failed = true;
        diagnostic(gdb, error->message, EPROTO);
        return; /* Parser callback cannot destroy/reinitialize its parser. */
    }
    if (gdb->closing || gdb->protocol_failed) {
        tb_mi_record_free(record);
        return;
    }

    if (record->kind == TB_MI_PROMPT && !gdb->prompted) {
        gdb->prompted = true;
        const char *const async[]    = {"mi-async", "on"};
        const char *const all_stop[] = {"non-stop", "off"};
        gdb->setup_left = 2;
        if (!enqueue(gdb, "-gdb-set", async, 2, TB_GDB_SESSION, 0, gdb->startup_ms, NULL, true) ||
            !enqueue(gdb, "-gdb-set", all_stop, 2, TB_GDB_SESSION, 0, gdb->startup_ms, NULL, true)) {
            gdb->protocol_failed = true;
        }
    } else if (record->kind == TB_MI_RESULT) {
        Request_t *request = NULL;
        for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
            Request_t *candidate = &gdb->requests[i];
            if (candidate->wire != NULL && candidate->written == candidate->length && record->token != NULL) {
                char token[32];
                (void)snprintf(token, sizeof(token), "%" PRIu64, candidate->token);
                if (strcmp(token, record->token) == 0) {
                    request = candidate;
                    break;
                }
            }
        }

        if (request == NULL) {
            char resume[32];
            (void)snprintf(resume, sizeof(resume), "%" PRIu64, gdb->resume_token);
            if (gdb->resume_token && gdb->state == TB_GDB_RUNNING &&
                gdb->generation.stop == gdb->resume_stop && record->token &&
                strcmp(record->token, resume) == 0 && strcmp(record->klass, "error") == 0) {
                /* GDB can emit ^running, then ^error with the SAME token when
                 * hardware insertion aborts, without an asynchronous stop. */
                gdb->reconcile_pending = true;
                diagnostic(gdb, "Execution aborted after running result; verifying thread states.", 0);
            }
            event(gdb, TB_GDB_STALE, NULL, record, "unmatched or late MI token", 26, 0);
        } else if (tb_gdb_now_ms() >= request->deadline) {
            bool setup = request->setup;
            complete(gdb, request, TB_GDB_TIMEOUT, NULL);
            event(gdb, TB_GDB_STALE, NULL, record, "MI reply arrived after deadline", 31, 0);
            if (setup)
                gdb->protocol_failed = true;
        } else {
            bool stale   = obsolete(gdb, request);
            bool setup   = request->setup;
            bool exiting = !setup && !stale && strcmp(record->klass, "exit") == 0;
            if (setup && strcmp(record->klass, "done") != 0) {
                diagnostic(gdb, "debugger rejected asynchronous all-stop setup", EPROTO);
                gdb->protocol_failed = true;
            }
            if (!setup && !stale && request->generation.stop == gdb->generation.stop &&
                strcmp(record->klass, "running") == 0) {
                execution_state(gdb, TB_GDB_RUNNING);
                gdb->resume_token = request->token;
                gdb->resume_stop  = gdb->generation.stop;
            }
            if (request->state_query && !stale && request->generation.stop == gdb->generation.stop &&
                (gdb->state == TB_GDB_RUNNING || gdb->state == TB_GDB_STOPPED)) {
                if (strcmp(record->klass, "done") == 0 && threads_stopped(record) &&
                    (!request->require_frame || current_stop_frame(record))) {
                    execution_state(gdb, TB_GDB_STOPPED);
                    event(gdb, TB_GDB_RECONCILED, NULL, record, NULL, 0, 0);
                    diagnostic(gdb, "GDB confirms all threads stopped after execution-state verification.",
                               0);
                } else {
                    diagnostic(
                        gdb,
                        "Could not confirm stopped execution/current frame; retained state is unconfirmed. "
                        "Use Pause or close.",
                        0);
                }
            }

            complete(gdb, request, stale ? TB_GDB_STALE : TB_GDB_REPLY, record);
            if (exiting)
                shutting_down(gdb, false);
            if (setup && !gdb->protocol_failed && --gdb->setup_left == 0)
                state_set(gdb, TB_GDB_READY);
        }
    } else if (record->kind == TB_MI_EXEC && gdb->state != TB_GDB_STARTING) {
        if (strcmp(record->klass, "running") == 0) {
            execution_state(gdb, TB_GDB_RUNNING);
        } else if (strcmp(record->klass, "stopped") == 0) {
            const TbMiValue_t *reason = tb_mi_find(record->results, "reason");
            bool exited = reason != NULL && reason->type == TB_MI_STRING && reason->string.length >= 6 &&
                          memcmp(reason->string.data, "exited", 6) == 0;
            execution_state(gdb, exited ? TB_GDB_EXITED : TB_GDB_STOPPED);
        }
        event(gdb, TB_GDB_RECORD, NULL, record, NULL, 0, 0);
    } else {
        event(gdb, TB_GDB_RECORD, NULL, record, NULL, 0, 0);
    }

    tb_mi_record_free(record);
}


static int next_write(const TbGdb_t *gdb)
{
    int next = -1;
    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
        const Request_t *candidate = &gdb->requests[i];
        if (candidate->wire != NULL && candidate->written < candidate->length &&
            (next < 0 || candidate->token < gdb->requests[next].token)) {
            next = (int)i;
        }
    }

    return next;
}


size_t tb_gdb_pollfds(const TbGdb_t *gdb, struct pollfd fds[3])
{
    if (gdb == NULL || fds == NULL)
        return 0;

    fds[0] = (struct pollfd) {
        gdb->output,
        POLLIN,
        0
    };

    fds[1] = (struct pollfd) {
        gdb->error,
        POLLIN,
        0
    };

    fds[2] = (struct pollfd) {
        gdb->input,
        next_write(gdb) >= 0 ? POLLOUT : 0,
        0
    };

    return 3;
}


int tb_gdb_timeout(const TbGdb_t *gdb, int maximum_ms)
{
    if (gdb == NULL || gdb->state == TB_GDB_DISCONNECTED)
        return maximum_ms;

    int      limit    = maximum_ms < 0 || maximum_ms > 25 ? 25 : maximum_ms;
    uint64_t now      = tb_gdb_now_ms();
    uint64_t deadline = now + (unsigned)limit;
    if (gdb->closing && gdb->pid > 0 && gdb->shutdown_deadline < deadline)
        deadline = gdb->shutdown_deadline;
    if (gdb->pid == 0 && gdb->drain_deadline < deadline)
        deadline = gdb->drain_deadline;
    if (!gdb->closing && gdb->state == TB_GDB_STARTING && gdb->startup_deadline < deadline)
        deadline = gdb->startup_deadline;
    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
        if (gdb->requests[i].wire != NULL && gdb->requests[i].deadline < deadline)
            deadline = gdb->requests[i].deadline;
    }

    uint64_t rejection = tb_mi_parser_deadline(&gdb->parser);
    if (!gdb->closing && rejection && rejection < deadline)
        deadline = rejection;

    return deadline <= now ? 0 : (int)(deadline - now);
}


static void read_pipe(TbGdb_t *gdb, bool stderr_pipe)
{
    int    *fd     = stderr_pipe ? &gdb->error : &gdb->output;
    char    buffer[4096];
    size_t  budget = TB_GDB_IO_BUDGET;

    while (*fd >= 0 && budget != 0) {
        size_t  maximum = budget < sizeof(buffer) ? budget : sizeof(buffer);
        ssize_t length  = read(*fd, buffer, maximum);
        if (length > 0) {
            budget -= (size_t)length;
            if (stderr_pipe) {
                size_t room   = sizeof(gdb->startup_error) - 1 - gdb->startup_error_length;
                size_t copied = (size_t)length < room ? (size_t)length : room;
                memcpy(gdb->startup_error + gdb->startup_error_length, buffer, copied);
                gdb->startup_error_length                     += copied;
                gdb->startup_error[gdb->startup_error_length]  = '\0';
                event(gdb, TB_GDB_STDERR, NULL, NULL, buffer, (size_t)length, 0);
            } else {
                (void)tb_mi_feed(&gdb->parser, buffer, (size_t)length, parsed, gdb);
                if (gdb->protocol_failed) {
                    broken(gdb, "invalid debugger protocol; closing session", EPROTO);
                    break;
                }
            }
        } else if (length == 0) {
            fd_close(fd);
            if (!stderr_pipe)
                (void)tb_mi_finish(&gdb->parser, parsed, gdb);
            break;
        } else {
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                broken(gdb, "cannot read debugger pipe", errno);
                fd_close(fd);
            }
            break;
        }
    }
}


/* Keep SIGPIPE policy local to this single-threaded controller's write.
 * Preserve a previously pending signal and restore the caller's mask. */
static ssize_t pipe_write(int fd, const char *data, size_t length)
{
    sigset_t blocked, old, pending;
    (void)sigemptyset(&blocked);
    (void)sigaddset(&blocked, SIGPIPE);
    if (sigprocmask(SIG_BLOCK, &blocked, &old) != 0)
        return -1;

    if (sigpending(&pending) != 0) {
        int saved = errno;
        (void)sigprocmask(SIG_SETMASK, &old, NULL);
        errno = saved;
        return -1;
    }

    ssize_t sent  = write(fd, data, length);
    int     saved = errno;
    if (sent < 0 && saved == EPIPE && sigismember(&pending, SIGPIPE) == 0) {
        const struct timespec zero = {0};
        while (sigtimedwait(&blocked, NULL, &zero) < 0 && errno == EINTR) {
        }
    }

    (void)sigprocmask(SIG_SETMASK, &old, NULL);
    errno = saved;

    return sent;
}


static void write_commands(TbGdb_t *gdb)
{
    size_t budget = TB_GDB_IO_BUDGET;
    int    next;

    while (!gdb->closing && gdb->input >= 0 && budget != 0 && (next = next_write(gdb)) >= 0) {
        Request_t *request = &gdb->requests[next];
        TbGdbGuardInventory_t inventory = request->cli == TB_GDB_CLI_ARBITRARY
            ? guard_inventory(gdb) : (TbGdbGuardInventory_t) {0};
        bool provenance = !request->cli_required ||
            (request->cli != TB_GDB_CLI_NONE &&
             (!request->cli_stop || gdb->state == TB_GDB_STOPPED) &&
             (request->cli != TB_GDB_CLI_ARBITRARY ||
              (gdb->qualification == TB_GDB_GUARD_DISQUALIFIED && request->cli_authorization &&
               request->cli_authorization <= gdb->console_grant && !inventory.installed &&
               !inventory.pending && !inventory.uncertain)));
        if (request->written == 0 && (!provenance ||
            (request->execution && !execution_allowed(gdb)) || obsolete(gdb, request) ||
            (request->guard && !request->guard(request->guard_context)))) {
            complete(gdb, request, TB_GDB_STALE, NULL);
            continue;
        }
        size_t amount = request->length - request->written;
        if (amount > budget)
            amount = budget;
        ssize_t sent = pipe_write(gdb->input, request->wire + request->written, amount);
        if (sent > 0) {
            request->written += (size_t)sent;
            budget           -= (size_t)sent;
        } else {
            if (sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                broken(gdb, "cannot write debugger command", errno);
            break;
        }
    }
}


void tb_gdb_close(TbGdb_t *gdb)
{
    if (gdb == NULL || gdb->state == TB_GDB_DISCONNECTED || gdb->closing)
        return;

    /* The native session releases its target before this process primitive.
     * Never turn debugger cleanup into process-group killing. */
    shutting_down(gdb, false);
}


static void reap(TbGdb_t *gdb);
void tb_gdb_abort(TbGdb_t *gdb)
{
    if (!gdb || gdb->state == TB_GDB_DISCONNECTED)
        return;

    if (gdb->pid > 0)
        reap(gdb);
    if (gdb->pid > 0)
        (void)kill(gdb->pid, SIGKILL);
    shutting_down(gdb, true);
    gdb->shutdown_stage = 1;
}


static void deadlines(TbGdb_t *gdb)
{
    uint64_t now = tb_gdb_now_ms();
    if (!gdb->closing && tb_mi_parser_expire(&gdb->parser, parsed, gdb) != TB_MI_OK)
        broken(gdb, "bounded result rejection expired", EPROTO);
    if (!gdb->closing && gdb->state == TB_GDB_STARTING && now >= gdb->startup_deadline)
        broken(gdb, "debugger startup timed out", ETIMEDOUT);
    for (size_t i = 0; i < TB_GDB_MAX_PENDING && !gdb->closing; ++i) {
        Request_t *request = &gdb->requests[i];
        if (request->wire == NULL || now < request->deadline)
            continue;

        bool partial = request->written != 0 && request->written != request->length;
        bool setup   = request->setup;
        complete(gdb, request, TB_GDB_TIMEOUT, NULL);
        if (partial || setup)
            broken(gdb, "debugger command timed out during write/setup", ETIMEDOUT);
    }
    if (gdb->closing && gdb->pid > 0 && now >= gdb->shutdown_deadline) {
        int signal_number = gdb->shutdown_stage == 0 ? SIGTERM : SIGKILL;
        if (kill(gdb->pid, signal_number) != 0 && errno != ESRCH)
            diagnostic(gdb, "cannot signal owned debugger", errno);
        ++gdb->shutdown_stage;
        gdb->shutdown_deadline = now + 200;
    }
}


static void reap(TbGdb_t *gdb)
{
    int   status = 0;
    pid_t child  = waitpid(gdb->pid, &status, WNOHANG);
    if (child == 0 || (child < 0 && errno == EINTR))
        return;

    if (child < 0 && errno != ECHILD) {
        broken(gdb, "cannot reap debugger", errno);
        return;
    }

    /* Clear ownership BEFORE callbacks or any future signal, including ECHILD
     * if an embedding application's SIGCHLD handler already reaped the child. */
    gdb->pid            = 0;
    gdb->drain_deadline = tb_gdb_now_ms() + 200;
    if (child < 0) {
        status = -1;
        diagnostic(gdb, "debugger child was reaped outside controller", ECHILD);
    }
    event(gdb, TB_GDB_CHILD_EXIT, NULL, NULL, NULL, 0, status);
}


void tb_gdb_pump(TbGdb_t *gdb, int wait_ms)
{
    if (gdb == NULL || gdb->state == TB_GDB_DISCONNECTED)
        return;

    if (gdb->pid > 0)
        reap(gdb);
    deadlines(gdb);

    struct pollfd fds[3];
    (void)tb_gdb_pollfds(gdb, fds);
    int ready = poll(fds, 3, tb_gdb_timeout(gdb, wait_ms));
    if (ready < 0 && errno == EINTR)
        return;

    if (ready < 0)
        broken(gdb, "debugger poll failed", errno);

    deadlines(gdb); /* Never transmit queued commands after their deadline. */
    if (fds[0].revents != 0)
        read_pipe(gdb, false);
    if (fds[1].revents != 0)
        read_pipe(gdb, true);
    if (fds[2].revents != 0)
        write_commands(gdb);

    if (gdb->reconcile_pending && !gdb->closing && tb_gdb_pending(gdb) < TB_GDB_MAX_PENDING) {
        bool stopped           = gdb->reconcile_stopped;
        gdb->reconcile_pending = gdb->reconcile_stopped = false;
        if (gdb->state == TB_GDB_RUNNING || (stopped && gdb->state == TB_GDB_STOPPED)) {
            uint64_t token = 0;
            if (enqueue(gdb, "-thread-info", NULL, 0, TB_GDB_SESSION, 0, 1000, &token, false)) {
                for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i) {
                    if (gdb->requests[i].token == token) {
                        gdb->requests[i].state_query   = true;
                        gdb->requests[i].require_frame = stopped;
                        break;
                    }
                }
            }
        }
    }

    const unsigned input_errors = (unsigned)POLLERR | (unsigned)POLLHUP | (unsigned)POLLNVAL;
    if (((unsigned)fds[2].revents & input_errors) != 0) {
        if (!gdb->prompted && gdb->state == TB_GDB_STARTING) {
            fd_close(&gdb->input); /* Drain startup diagnostics before deciding fallback. */
        } else {
            broken(gdb, "debugger command input closed", EPIPE);
        }
    }
    if (gdb->pid > 0)
        reap(gdb);

    if (gdb->pid == 0 && tb_gdb_now_ms() >= gdb->drain_deadline && (gdb->output >= 0 || gdb->error >= 0)) {
        diagnostic(gdb, "closing pipes retained after debugger exit", EPIPE);
        fd_close(&gdb->output);
        fd_close(&gdb->error);
    }

    if (gdb->pid == 0 && gdb->output < 0 && gdb->error < 0) {
        bool fallback = !gdb->closing && !gdb->prompted && gdb->version == 3 &&
                        strstr(gdb->startup_error, "mi3") != NULL &&
                        strstr(gdb->startup_error, "Interpreter") != NULL &&
                        strstr(gdb->startup_error, "unrecognized") != NULL;
        fd_close(&gdb->input);
        if (fallback) {
            diagnostic(gdb, "MI3 interpreter unavailable; retrying MI2 before target connection", 0);
            tb_mi_parser_destroy(&gdb->parser);
            result_parser(gdb);
            gdb->version          = 2;
            gdb->startup_deadline = tb_gdb_now_ms() + gdb->startup_ms;
            (void)spawn_peer(gdb);
        } else {
            if (!gdb->closing)
                diagnostic(gdb, "debugger exited or closed its output", 0);
            cancel_all(gdb);
            tb_mi_parser_destroy(&gdb->parser);
            state_set(gdb, TB_GDB_DISCONNECTED);
        }
    } else if (!gdb->closing && gdb->output < 0 && gdb->prompted) {
        broken(gdb, "debugger MI output reached EOF", EPIPE);
    }

    if (gdb->state != TB_GDB_DISCONNECTED)
        deadlines(gdb);
}


TbGdbState_e tb_gdb_state(const TbGdb_t *gdb)
{
    return gdb->state;
}


TbGdbGeneration_t tb_gdb_generation(const TbGdb_t *gdb)
{
    return gdb->generation;
}


pid_t tb_gdb_pid(const TbGdb_t *gdb)
{
    return gdb->pid;
}


int tb_gdb_mi_version(const TbGdb_t *gdb)
{
    return gdb->version;
}


size_t tb_gdb_pending(const TbGdb_t *gdb)
{
    size_t count = 0;
    for (size_t i = 0; i < TB_GDB_MAX_PENDING; ++i)
        count += gdb->requests[i].wire != NULL;

    return count;
}
