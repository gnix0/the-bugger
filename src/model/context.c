#include "model/context.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    QUERY_NONE,
    QUERY_THREADS,
    QUERY_CURRENT,
    QUERY_FRAMES,
    QUERY_ARGUMENTS,
    SELECT_THREAD,
    SELECT_FRAME,
    READ_ARGUMENTS
} Query_e;

enum { COOKIE_BASE = 6000 };

typedef struct {
    char     id[32];
    char     target[128];
    uint64_t identity;
} ThreadLife_t;

struct tb_context {
    TbGdb_t             *gdb;
    TbContextSnapshot_t  snapshot;
    TbContextSnapshot_t  next;
    bool                 visible_threads;
    bool                 visible_frames;
    bool                 required;
    bool                 dirty;
    bool                 invalidate;
    bool                 waiting;
    bool                 failed;
    bool                 interlock;
    bool                 select_thread;
    bool                 select_frame;
    bool                 frame_only;
    bool                 registers_required;
    bool                 memory_required;
    bool                 variables_required;
    char                 desired_thread[32];
    char                 selection_error[192];
    int                  desired_frame;
    int                  first_frame;
    Query_e              query;
    uint64_t             revision;
    uint64_t             next_lifetime;
    bool                 stack_required;
    uint64_t             write_owner;
    uint64_t             write_uncertain;
    TbGdbGeneration_t    last_write;
    bool                 write_unresolved;
    ThreadLife_t         lives[TB_CONTEXT_THREADS];
};

static bool selection_current(const TbContext_t *context);

/* Render-safe owned bytes; MI strings may include NUL/control characters. */
static void text(char *out, size_t capacity, const TbMiValue_t *value)
{
    size_t used = 0;
    if (value && value->type == TB_MI_STRING) {
        for (size_t i = 0; i < value->string.length && used + 1 < capacity; ++i) {
            unsigned char c = (unsigned char)value->string.data[i];
            if (c >= 32 && c < 127) {
                out[used++] = (char)c;
            } else if (used + 4 < capacity) {
                static const char digits[] = "0123456789abcdef";
                out[used++] = '\\';
                out[used++] = 'x';
                out[used++] = digits[c / 16];
                out[used++] = digits[c % 16];
            }
        }
    }
    out[used] = '\0';
}


static int number(const TbMiValue_t *value)
{
    if (!value || value->type != TB_MI_STRING || value->string.length == 0)
        return -1;

    unsigned result = 0;
    for (size_t i = 0; i < value->string.length; ++i) {
        unsigned char c = (unsigned char)value->string.data[i];
        if (c < '0' || c > '9' || result > ((unsigned)INT_MAX - (c - '0')) / 10)
            return -1;

        result = result * 10 + c - '0';
    }

    return (int)result;
}


static void frame(TbFrame_t *out, const TbMiValue_t *value)
{
    memset(out, 0, sizeof(*out));
    out->level = out->line = -1;
    if (!value || value->type != TB_MI_TUPLE)
        return;

    out->level = number(tb_mi_find(value->children, "level"));
    out->line  = number(tb_mi_find(value->children, "line"));
    text(out->address, sizeof(out->address), tb_mi_find(value->children, "addr"));
    text(out->function, sizeof(out->function), tb_mi_find(value->children, "func"));

    const TbMiValue_t *file = tb_mi_find(value->children, "fullname");
    if (!file)
        file = tb_mi_find(value->children, "file");
    text(out->file, sizeof(out->file), file);
    if (file && file->type == TB_MI_STRING && file->string.length < sizeof(out->path) &&
        memchr(file->string.data, '\0', file->string.length) == NULL) {
        memcpy(out->path, file->string.data, file->string.length);
        out->path[file->string.length] = '\0';
    }

    text(out->from, sizeof(out->from), tb_mi_find(value->children, "from"));
    text(out->architecture, sizeof(out->architecture), tb_mi_find(value->children, "arch"));
}


TbContext_t *tb_context_create(TbGdb_t *gdb)
{
    TbContext_t *context = calloc(1, sizeof(*context));
    if (context) {
        context->gdb = gdb;
        tb_context_reset(context);
    }

    return context;
}


void tb_context_destroy(TbContext_t *context)
{
    free(context);
}


void tb_context_reset(TbContext_t *context)
{
    TbGdb_t  *gdb      = context->gdb;
    uint64_t  revision = context->revision;

    memset(context, 0, sizeof(*context));
    context->gdb                     = gdb;
    context->snapshot.stale          = true;
    context->snapshot.selected.level = context->snapshot.stopped.level = -1;
    context->revision                = revision + 1;
}


const TbContextSnapshot_t *tb_context_snapshot(const TbContext_t *context)
{
    return &context->snapshot;
}


uint64_t tb_context_revision(const TbContext_t *context)
{
    return context->revision;
}


static void stale(TbContext_t *context)
{
    context->frame_only          = false;
    context->dirty               = true;
    context->snapshot.stale      = true;
    context->snapshot.refreshing = tb_gdb_state(context->gdb) == TB_GDB_STOPPED;
    ++context->revision;
}


bool tb_context_frame_pending(const TbContext_t *context)
{
    return context->frame_only;
}


void tb_context_refresh(TbContext_t *context)
{
    tb_gdb_context_changed(context->gdb);
    stale(context);
}


void tb_context_visible(TbContext_t *context, bool threads, bool frames)
{
    if ((threads && !context->visible_threads) || (frames && !context->visible_frames))
        stale(context);
    context->visible_threads = threads;
    context->visible_frames  = frames;
}


void tb_context_require(TbContext_t *context, bool required)
{
    /* Code visibility adds demand, not a different selected frame. Reuse the
     * current snapshot so a resize cannot expire an unrelated edit review. */
    if (required && !context->required && !selection_current(context))
        stale(context);

    context->required = required;
}


void tb_context_registers(TbContext_t *context, bool required)
{
    if (required && !context->registers_required && !context->snapshot.ready)
        stale(context);
    context->registers_required = required;
}


void tb_context_memory(TbContext_t *context, bool required)
{
    if (required && !context->memory_required && !context->snapshot.ready)
        stale(context);
    context->memory_required = required;
}


void tb_context_variables(TbContext_t *context, bool required)
{
    if (required && !context->variables_required && !context->snapshot.ready)
        stale(context);
    context->variables_required = required;
}


static ThreadLife_t *life(TbContext_t *context, const char *id, bool create)
{
    ThreadLife_t *empty = NULL;

    for (size_t i = 0; i < TB_CONTEXT_THREADS; ++i) {
        ThreadLife_t *entry = &context->lives[i];
        if (entry->identity && strcmp(entry->id, id) == 0)
            return entry;

        if (!entry->identity && !empty)
            empty = entry;
    }
    if (!create || !empty || !*id)
        return NULL;

    (void)snprintf(empty->id, sizeof(empty->id), "%s", id);
    empty->identity = ++context->next_lifetime;

    return empty;
}


uint64_t tb_context_thread_lifetime(const TbContext_t *context, const char *id)
{
    if (!id || !*id)
        return 0;

    for (size_t i = 0; i < TB_CONTEXT_THREADS; ++i) {
        if (context->lives[i].identity && strcmp(context->lives[i].id, id) == 0)
            return context->lives[i].identity;
    }

    return 0;
}


bool tb_context_lifetime_live(const TbContext_t *context, uint64_t identity)
{
    if (!identity)
        return false;

    for (size_t i = 0; i < TB_CONTEXT_THREADS; ++i) {
        if (context->lives[i].identity == identity)
            return true;
    }

    return false;
}


void tb_context_stack(TbContext_t *context, bool required)
{
    if (required && !context->stack_required && !context->snapshot.ready)
        stale(context);
    context->stack_required = required;
}


/* A complete validated inventory can retain associations. Partial/malformed
 * inventories cannot prove continuity, so declarations lose association. */
static void inventory(TbContext_t *context, bool valid)
{
    TbContextSnapshot_t *next = &context->next;
    if (!valid || next->threads_limited) {
        memset(context->lives, 0, sizeof(context->lives));
        return;
    }

    for (size_t i = 0; i < TB_CONTEXT_THREADS; ++i) {
        ThreadLife_t *entry = &context->lives[i];

        bool          found = false;
        for (size_t j = 0; j < next->thread_count; ++j) {
            if (strcmp(entry->id, next->threads[j].id) == 0) {
                found = true;
                break;
            }
        }
        if (!found)
            memset(entry, 0, sizeof(*entry));
    }

    for (size_t i = 0; i < next->thread_count; ++i) {
        TbThread_t   *thread = &next->threads[i];
        ThreadLife_t *entry  = life(context, thread->id, true);
        if (!entry)
            continue;

        if (*entry->target && *thread->target && strcmp(entry->target, thread->target) != 0)
            entry->identity = ++context->next_lifetime;
        (void)snprintf(entry->target, sizeof(entry->target), "%s", thread->target);
        thread->lifetime = entry->identity;
    }
}


static void parse_threads(TbContext_t *context, const TbMiRecord_t *record)
{
    TbContextSnapshot_t *next = &context->next;
    const TbMiValue_t   *list = tb_mi_find(record->results, "threads");
    if (!list || list->type != TB_MI_LIST) {
        (void)snprintf(next->error, sizeof(next->error), "GDB returned no structured thread list.");
        inventory(context, false);
        return;
    }

    text(next->selected_thread, sizeof(next->selected_thread),
         tb_mi_find(record->results, "current-thread-id"));

    bool valid = true;
    for (const TbMiValue_t *item = list->children; item; item = item->next) {
        if (next->thread_count == TB_CONTEXT_THREADS) {
            next->threads_limited = true;
            break;
        }
        if (item->type != TB_MI_TUPLE || number(tb_mi_find(item->children, "id")) <= 0) {
            valid = false;
            continue;
        }
        TbThread_t *thread = &next->threads[next->thread_count++];
        text(thread->id, sizeof(thread->id), tb_mi_find(item->children, "id"));
        text(thread->target, sizeof(thread->target), tb_mi_find(item->children, "target-id"));
        text(thread->name, sizeof(thread->name), tb_mi_find(item->children, "name"));
        text(thread->state, sizeof(thread->state), tb_mi_find(item->children, "state"));
        frame(&thread->frame, tb_mi_find(item->children, "frame"));
    }

    for (size_t i = 0; i < next->thread_count; ++i) {
        for (size_t j = 0; j < i; ++j) {
            if (strcmp(next->threads[i].id, next->threads[j].id) == 0)
                valid = false;
        }
    }
    inventory(context, valid);
    if (!next->selected_thread[0])
        (void)snprintf(next->error, sizeof(next->error), "GDB did not identify a selected thread.");
}


static void parse_frames(TbContext_t *context, const TbMiRecord_t *record)
{
    const TbMiValue_t *list = tb_mi_find(record->results, "stack");
    if (!list || list->type != TB_MI_LIST) {
        (void)snprintf(context->next.stack_error, sizeof(context->next.stack_error),
                       "GDB returned no structured stack.");
        return;
    }
    for (const TbMiValue_t *item = list->children; item; item = item->next) {
        if (context->next.frame_count == TB_CONTEXT_FRAMES) {
            context->next.more_frames = true;
            break;
        }
        if (item->type != TB_MI_TUPLE)
            continue;

        frame(&context->next.frames[context->next.frame_count], item);
        if (context->next.frames[context->next.frame_count].level >= 0)
            ++context->next.frame_count;
    }
}


static void parse_arguments(TbContextSnapshot_t *snapshot, const TbMiRecord_t *record, bool values)
{
    const TbMiValue_t *list = tb_mi_find(record->results, "stack-args");
    if (!list || list->type != TB_MI_LIST) {
        (void)snprintf(snapshot->arguments_error, sizeof(snapshot->arguments_error),
                       "Frame arguments unavailable.");
        return;
    }

    bool matched = false;
    for (const TbMiValue_t *item = list->children; item; item = item->next) {
        if (item->type != TB_MI_TUPLE)
            continue;

        int level = number(tb_mi_find(item->children, "level"));
        if (values && level != snapshot->selected.level)
            continue;

        for (size_t i = 0; i < snapshot->frame_count; ++i) {
            TbFrame_t *out = &snapshot->frames[i];
            if (out->level != level)
                continue;

            const TbMiValue_t *args = tb_mi_find(item->children, "args");
            if (!args || args->type != TB_MI_LIST)
                continue;

            matched = true;
            size_t used         = 0;
            out->arguments[0]   = 0;
            out->arguments_read = values;
            for (const TbMiValue_t *arg = args->children; arg && used + 1 < sizeof(out->arguments);
                 arg = arg->next) {
                char name[64], value[128];
                if (arg->type == TB_MI_STRING && (!arg->name || strcmp(arg->name, "name") != 0))
                    continue;

                text(name, sizeof(name), arg->type == TB_MI_STRING ? arg : tb_mi_find(arg->children, "name"));
                if (!*name)
                    continue;

                const TbMiValue_t *v = values ? tb_mi_find(arg->children, "value") : NULL;
                text(value, sizeof(value), v);
                int written = snprintf(out->arguments + used, sizeof(out->arguments) - used, "%s%s=%s",
                                       used ? ", " : "", name,
                                       v        ? value
                                       : values ? "<aggregate/unavailable>"
                                                : "<read required>");
                if (written < 0 || (size_t)written >= sizeof(out->arguments) - used)
                    break;

                used += (size_t)written;
            }
            if (!values)
                memcpy(out->argument_names, out->arguments, sizeof(out->argument_names));
        }
    }

    if (values && !matched) {
        (void)snprintf(snapshot->arguments_error, sizeof(snapshot->arguments_error),
                       "Selected frame arguments unavailable.");
    }
}


bool tb_context_event(TbContext_t *context, const TbGdbEvent_t *event)
{
    if (event->cookie > COOKIE_BASE && event->cookie <= COOKIE_BASE + READ_ARGUMENTS &&
        (event->kind == TB_GDB_REPLY || event->kind == TB_GDB_STALE || event->kind == TB_GDB_TIMEOUT ||
         event->kind == TB_GDB_CANCELLED)) {
        context->waiting = false;
        if (event->kind == TB_GDB_STALE || event->kind == TB_GDB_CANCELLED) {
            stale(context);
            context->query = QUERY_NONE;
            return true;
        }

        Query_e query = (Query_e)(event->cookie - COOKIE_BASE);
        if (query == READ_ARGUMENTS) {
            /* A refresh can invalidate the snapshot before the controller's
             * generation changes (e.g. newly visible inspectors). */
            if (!context->snapshot.stale && !context->dirty && !context->invalidate &&
                tb_gdb_state(context->gdb) == TB_GDB_STOPPED) {
                if (event->kind == TB_GDB_REPLY && strcmp(event->record->klass, "done") == 0) {
                    parse_arguments(&context->snapshot, event->record, true);
                } else {
                    text(context->snapshot.arguments_error, sizeof(context->snapshot.arguments_error),
                         event->record ? tb_mi_find(event->record->results, "msg") : NULL);
                    if (!*context->snapshot.arguments_error) {
                        (void)snprintf(context->snapshot.arguments_error,
                                       sizeof(context->snapshot.arguments_error),
                                       "Argument read failed; use Read Args to retry.");
                    }
                }
            }
            context->query = QUERY_NONE;
            ++context->revision;
            return true;
        }
        context->failed = event->kind != TB_GDB_REPLY || strcmp(event->record->klass, "done") != 0;
        if (context->failed) {
            char *error = query >= SELECT_THREAD     ? context->selection_error
                                       : query == QUERY_THREADS   ? context->next.error
                                       : query == QUERY_ARGUMENTS ? context->next.arguments_error
                                                                  : context->next.stack_error;
            const TbMiValue_t *msg   = event->record ? tb_mi_find(event->record->results, "msg") : NULL;
            text(error, 192, msg);
            if (!*error)
                (void)snprintf(error, 192, "Context request timed out or failed; refresh to retry.");
        } else if (query == QUERY_THREADS) {
            parse_threads(context, event->record);
        } else if (query == QUERY_CURRENT) {
            frame(&context->next.selected, tb_mi_find(event->record->results, "frame"));
            if (context->next.selected.level < 0) {
                (void)snprintf(context->next.stack_error, sizeof(context->next.stack_error),
                               "GDB did not supply the selected frame.");
            }
        } else if (query == QUERY_FRAMES) {
            parse_frames(context, event->record);
        } else if (query == QUERY_ARGUMENTS) {
            parse_arguments(&context->next, event->record, false);
        }
        context->query = query;
        ++context->revision;
        return true;
    }

    const TbMiRecord_t *record = event->record;
    if (event->kind == TB_GDB_RECORD && record && record->kind == TB_MI_NOTIFY) {
        if (strcmp(record->klass, "thread-created") == 0 || strcmp(record->klass, "thread-exited") == 0) {
            char id[32];
            text(id, sizeof(id), tb_mi_find(record->results, "id"));
            ThreadLife_t *entry = life(context, id, false);
            if (entry)
                memset(entry, 0, sizeof(*entry));
            if (strcmp(record->klass, "thread-created") == 0)
                (void)life(context, id, true);
        } else if (strcmp(record->klass, "thread-group-exited") == 0 ||
                   strcmp(record->klass, "thread-group-started") == 0) {
            memset(context->lives, 0, sizeof(context->lives));
        }
    }
    if (event->kind == TB_GDB_STATE &&
        (tb_gdb_state(context->gdb) == TB_GDB_DISCONNECTED || tb_gdb_state(context->gdb) == TB_GDB_EXITED)) {
        memset(context->lives, 0, sizeof(context->lives));
    }

    if (event->kind == TB_GDB_RECONCILED && record) {
        char current[32];
        text(current, sizeof(current), tb_mi_find(record->results, "current-thread-id"));
        const TbMiValue_t *threads          = tb_mi_find(record->results, "threads");
        context->snapshot.stopped_thread[0] = 0;
        frame(&context->snapshot.stopped, NULL);
        context->first_frame   = 0;
        context->select_thread = context->select_frame = false;
        stale(context);
        for (const TbMiValue_t *item = threads ? threads->children : NULL; item; item = item->next) {
            char id[32];
            text(id, sizeof(id), tb_mi_find(item->children, "id"));
            if (strcmp(id, current) != 0)
                continue;

            (void)snprintf(context->snapshot.stopped_thread, sizeof(context->snapshot.stopped_thread), "%s",
                           id);
            frame(&context->snapshot.stopped, tb_mi_find(item->children, "frame"));
            break;
        }
    }

    if (event->kind == TB_GDB_STATE) {
        TbGdbState_e state = tb_gdb_state(context->gdb);
        if (state == TB_GDB_RUNNING || state == TB_GDB_EXITED || state == TB_GDB_DISCONNECTED) {
            stale(context);
            context->snapshot.refreshing = false;
            context->select_thread       = context->select_frame = false;
        }
    }

    if (event->kind == TB_GDB_RECORD && record) {
        if (record->kind == TB_MI_EXEC && strcmp(record->klass, "stopped") == 0) {
            text(context->snapshot.stopped_thread, sizeof(context->snapshot.stopped_thread),
                 tb_mi_find(record->results, "thread-id"));
            frame(&context->snapshot.stopped, tb_mi_find(record->results, "frame"));
            /* GDB's stop frame is the innermost frame and commonly omits level. */
            if (context->snapshot.stopped.level < 0 && *context->snapshot.stopped.address)
                context->snapshot.stopped.level = 0;
            context->first_frame                = 0;
            context->select_thread              = context->select_frame = false;
            stale(context);
        } else if (record->kind == TB_MI_NOTIFY && (strcmp(record->klass, "thread-created") == 0 ||
                                                    strcmp(record->klass, "thread-exited") == 0 ||
                                                    strcmp(record->klass, "thread-selected") == 0 ||
                                                    strcmp(record->klass, "thread-group-exited") == 0)) {
            context->invalidate = true;
            stale(context);
        }
    }

    return false;
}


static bool issue(TbContext_t *context, Query_e query, const char *operation, const char *const args[],
                  size_t count)
{
    context->query = query;
    context->waiting = tb_gdb_request(context->gdb, operation, args, count, TB_GDB_CONTEXT,
                                      COOKIE_BASE + (uint64_t)query, 3000, NULL);
    if (!context->waiting) {
        (void)snprintf(context->next.error, sizeof(context->next.error),
                       "Context request rejected; refresh after the target stops.");
        context->failed = true;
    }

    return context->waiting;
}


static void publish(TbContext_t *context)
{
    context->next.ready      = true;
    context->next.stale      = false;
    context->next.refreshing = false;
    context->next.generation = tb_gdb_generation(context->gdb);
    if (*context->selection_error)
        (void)snprintf(context->next.error, sizeof(context->next.error), "%s", context->selection_error);

    context->snapshot = context->next;
    context->query    = QUERY_NONE;
    ++context->revision;
}


bool tb_context_write_blocked(const TbContext_t *context)
{
    return context->write_owner || context->write_uncertain;
}


bool tb_context_written(const TbContext_t *context)
{
    TbGdbGeneration_t current = tb_gdb_generation(context->gdb);

    return context->last_write.session == current.session && context->last_write.stop == current.stop &&
           context->last_write.session != 0;
}


bool tb_context_write_begin(TbContext_t *context, uint64_t cookie)
{
    TbGdbGeneration_t a = context->snapshot.generation, b = tb_gdb_generation(context->gdb);
    if (!cookie || context->interlock || tb_context_write_blocked(context) || context->waiting ||
        context->dirty || context->invalidate || !context->snapshot.ready || context->snapshot.stale ||
        tb_gdb_state(context->gdb) != TB_GDB_STOPPED || a.session != b.session || a.stop != b.stop ||
        a.context != b.context || !tb_gdb_reserve(context->gdb, cookie)) {
        return false;
    }

    context->write_owner         = cookie;
    context->last_write          = b;
    context->snapshot.stale      = true;
    context->snapshot.refreshing = false;
    ++context->revision;

    return true;
}


// Opaque request cookie and named outcome are distinct domains.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void tb_context_write_finish(TbContext_t *context, uint64_t cookie, TbWriteOutcome_e outcome)
{
    if (context->write_owner != cookie)
        return;

    tb_gdb_release(context->gdb, cookie);
    context->write_owner = 0;
    if (outcome != TB_WRITE_ACKNOWLEDGED)
        context->write_uncertain = cookie;
    context->write_unresolved    = outcome == TB_WRITE_UNRESOLVED;
    tb_context_refresh(context);
}


bool tb_context_write_reconcile(TbContext_t *context, uint64_t cookie)
{
    if (context->write_owner || context->write_unresolved || context->write_uncertain != cookie ||
        tb_gdb_pending(context->gdb) || tb_gdb_state(context->gdb) != TB_GDB_STOPPED ||
        !context->snapshot.ready || context->snapshot.stale) {
        return false;
    }

    context->write_uncertain = 0;

    return true;
}


void tb_context_pump(TbContext_t *context)
{
    if (context->write_owner)
        return;

    if (context->invalidate) {
        context->invalidate = false;
        tb_gdb_context_changed(context->gdb);
    }
    if (tb_gdb_state(context->gdb) != TB_GDB_STOPPED || context->waiting ||
        (!context->visible_threads && !context->visible_frames && !context->required &&
         !context->registers_required && !context->memory_required && !context->variables_required &&
         !context->stack_required)) {
        return;
    }

    if (context->select_thread) {
        context->select_thread = false;
        const char *const args[] = {context->desired_thread};
        (void)issue(context, SELECT_THREAD, "-thread-select", args, 1);
        return;
    }

    if (context->select_frame) {
        context->select_frame = false;

        char level[24];
        (void)snprintf(level, sizeof(level), "%d", context->desired_frame);
        const char *const args[] = {level};
        (void)issue(context, SELECT_FRAME, "-stack-select-frame", args, 1);
        return;
    }

    if (context->frame_only && context->query == SELECT_FRAME) {
        /* Same thread/stop: keep inventory and frame metadata, invalidate values. */
        context->next          = context->snapshot;
        context->next.error[0] = context->next.arguments_error[0] = 0;
        memset(&context->next.selected, 0, sizeof(context->next.selected));
        context->next.selected.level = context->next.selected.line = -1;
        for (size_t i = 0; i < context->next.frame_count; ++i) {
            TbFrame_t *f = &context->next.frames[i];
            memcpy(f->arguments, f->argument_names, sizeof(f->arguments));
            f->arguments_read = false;
        }
        context->dirty = false;
        (void)issue(context, QUERY_CURRENT, "-stack-info-frame", NULL, 0);
        return;
    }

    if (context->frame_only && context->query == QUERY_CURRENT) {
        if (context->next.selected.level >= 0 && context->next.selected.level != context->desired_frame) {
            (void)snprintf(context->next.error, sizeof(context->next.error),
                           "GDB selected a different frame; showing its reported context.");
        }
        context->frame_only = false;
        publish(context);
        return;
    }

    if (context->dirty || context->query >= SELECT_THREAD) {
        context->dirty = false;
        memset(&context->next, 0, sizeof(context->next));
        context->next.selected.level = -1;
        context->next.stopped        = context->snapshot.stopped;
        (void)snprintf(context->next.stopped_thread, sizeof(context->next.stopped_thread), "%s",
                       context->snapshot.stopped_thread);
        context->next.first_frame = context->first_frame;
        (void)issue(context, QUERY_THREADS, "-thread-info", NULL, 0);
        return;
    }

    if (context->query == QUERY_THREADS) {
        if (!*context->next.selected_thread || context->failed) {
            publish(context);
            return;
        }
        (void)issue(context, QUERY_CURRENT, "-stack-info-frame", NULL, 0);
    } else if (context->query == QUERY_CURRENT && context->visible_frames) {
        char low[24], high[24];
        (void)snprintf(low, sizeof(low), "%d", context->first_frame);
        (void)snprintf(high, sizeof(high), "%d", context->first_frame + TB_CONTEXT_FRAMES);
        const char *const args[] = {"--no-frame-filters", low, high};
        (void)issue(context, QUERY_FRAMES, "-stack-list-frames", args, 3);
    } else if (context->query == QUERY_FRAMES && context->next.frame_count) {
        char low[24], high[24];
        (void)snprintf(low, sizeof(low), "%d", context->first_frame);
        (void)snprintf(high, sizeof(high), "%d", context->next.frames[context->next.frame_count - 1].level);
        const char *const args[] = {"--no-frame-filters", "--no-values", low, high};
        (void)issue(context, QUERY_ARGUMENTS, "-stack-list-arguments", args, 4);
    } else if (context->query) {
        publish(context);
    }
}


void tb_context_interlock(TbContext_t *context, bool active)
{
    context->interlock = active;
}


bool tb_context_interlocked(const TbContext_t *context)
{
    return context->interlock;
}


static bool selection_current(const TbContext_t *context)
{
    TbGdbGeneration_t a = context->snapshot.generation, b = tb_gdb_generation(context->gdb);

    return context->snapshot.ready && !context->snapshot.stale && !context->select_thread &&
           !context->select_frame && a.session == b.session && a.stop == b.stop && a.context == b.context;
}


static bool select_thread(TbContext_t *context, const char *id, bool return_stopped)
{
    if (context->interlock)
        return false;

    if (!id || tb_gdb_state(context->gdb) != TB_GDB_STOPPED)
        return false;

    bool found = false;
    for (size_t i = 0; i < context->snapshot.thread_count; ++i) {
        if (strcmp(context->snapshot.threads[i].id, id) == 0) {
            found = true;
            break;
        }
    }
    if (!found)
        return false;

    if (selection_current(context) && strcmp(context->snapshot.selected_thread, id) == 0 &&
        (!return_stopped || context->snapshot.selected.level == 0)) {
        return true;
    }

    (void)snprintf(context->desired_thread, sizeof(context->desired_thread), "%s", id);
    context->select_thread      = true;
    context->select_frame       = false;
    context->first_frame        = 0;
    context->selection_error[0] = '\0';
    tb_context_refresh(context);

    return true;
}


bool tb_context_select_thread(TbContext_t *context, const char *id)
{
    return select_thread(context, id, false);
}


bool tb_context_return_stopped(TbContext_t *context)
{
    return select_thread(context, context->snapshot.stopped_thread, true);
}


bool tb_context_select_frame(TbContext_t *context, int level)
{
    if (context->interlock)
        return false;

    if (context->snapshot.stale || context->select_thread ||
        (context->waiting && context->query == SELECT_THREAD) ||
        tb_gdb_state(context->gdb) != TB_GDB_STOPPED) {
        return false;
    }

    bool found = false;
    for (size_t i = 0; i < context->snapshot.frame_count; ++i) {
        if (context->snapshot.frames[i].level == level) {
            found = true;
            break;
        }
    }
    if (!found)
        return false;

    if (selection_current(context) && context->snapshot.selected.level == level)
        return true;

    context->desired_frame      = level;
    context->select_frame       = true;
    context->selection_error[0] = '\0';
    tb_context_refresh(context);
    context->frame_only = true;

    return true;
}


bool tb_context_page(TbContext_t *context, int direction)
{
    if (context->snapshot.stale || !context->snapshot.ready || tb_gdb_state(context->gdb) != TB_GDB_STOPPED)
        return false;

    if (direction > 0 &&
        (!context->snapshot.more_frames || context->first_frame > TB_CONTEXT_MAX_LEVEL - TB_CONTEXT_FRAMES)) {
        return false;
    }
    if (direction < 0 && context->first_frame == 0)
        return false;

    context->first_frame += direction > 0 ? TB_CONTEXT_FRAMES : -TB_CONTEXT_FRAMES;
    tb_context_refresh(context);

    return true;
}


bool tb_context_read_arguments(TbContext_t *context)
{
    if (!context->visible_frames || !context->snapshot.ready || context->snapshot.stale || context->dirty ||
        context->invalidate || context->waiting || context->query != QUERY_NONE ||
        tb_gdb_state(context->gdb) != TB_GDB_STOPPED) {
        return false;
    }

    int selected = context->snapshot.selected.level;

    bool found    = false;
    for (size_t i = 0; i < context->snapshot.frame_count; ++i) {
        if (context->snapshot.frames[i].level == selected) {
            found = true;
            break;
        }
    }
    if (!found)
        return false;

    char level[24];
    (void)snprintf(level, sizeof(level), "%d", selected);
    const char *const args[]             = {"--no-frame-filters", "--simple-values", level, level};
    context->snapshot.arguments_error[0] = 0;
    if (!issue(context, READ_ARGUMENTS, "-stack-list-arguments", args, 4)) {
        context->query = QUERY_NONE;
        (void)snprintf(context->snapshot.arguments_error, sizeof(context->snapshot.arguments_error),
                       "Argument request rejected; use Read Args to retry.");
        ++context->revision;
        return false;
    }
    ++context->revision;

    return true;
}
