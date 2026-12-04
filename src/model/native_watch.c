#include "model/native_watch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    /* Stack metadata owns 9701 onward; session dispatch must not consume native
     * Watch completions through that earlier consumer. */
    NATIVE_WATCH_READ = 9801,
    NATIVE_WATCH_WRITE
};

struct tb_native_watch {
    TbGdb_t                   *gdb;
    TbContext_t               *context;
    TbSymbolPreparedFact_t    *fact;
    TbSymbolRuntimeGuard_t    *guard;
    TbSymbolRuntimeImages_t   *sample_images;
    TbSymbolRuntimeImages_t   *review_images;
    TbNativeWatchAdapter_t     adapter;
    TbNativeWatchAdapter_t     active;
    TbNativeWatchProof_t       proof;
    TbSymbolRuntimeLocation_t  location;
    TbSymbolRuntimeLocation_t  sampled;
    TbSymbolRuntimeLocation_t  reviewed;
    TbSymbolPreparedView_t     intent;
    TbNativeWatchView_t        view;
    TbGdbGeneration_t          generation;
    TbGdbGeneration_t          requested_generation;
    char                       review_thread[32];
    int                        review_frame;
    uint64_t                   review_thread_lifetime;
    uint64_t                   representation;
    uint64_t                   review_representation;
    uint64_t                   token;
    uint64_t                   epoch;
    uint64_t                   revision;
    uint64_t                   active_epoch;
    uint64_t                   sample_epoch;
    uint64_t                   requested_epoch;
    unsigned                   base;
    unsigned char              desired[TB_SYMBOL_SCALAR_BYTES];
    TbNativeWatchOperation_e   operation;
    TbWriteOutcome_e           completion;
    bool                       requested;
    bool                       pending;
    bool                       complete;
    bool                       write_finish;
    bool                       write_owned;
    bool                       rejected;
    bool                       unresolved;
};

static bool same_generation(TbGdbGeneration_t a, TbGdbGeneration_t b)
{
    return a.session == b.session && a.stop == b.stop && a.context == b.context;
}


static void failure(TbNativeWatch_t *watch, const char *message)
{
    if (watch->revision != UINT64_MAX)
        ++watch->revision;
    (void)snprintf(watch->view.error, sizeof(watch->view.error), "%s", message);
}


static bool same_location(const TbSymbolRuntimeLocation_t *a, const TbSymbolRuntimeLocation_t *b)
{
    return a->prepared.identity == b->prepared.identity && a->binding.receipt == b->binding.receipt &&
           a->binding.context.process == b->binding.context.process &&
           a->binding.context.instance == b->binding.context.instance &&
           a->binding.context.instance_revision == b->binding.context.instance_revision &&
           a->binding.mapping_evidence == b->binding.mapping_evidence && a->address == b->address &&
           a->bytes == b->bytes &&
           same_generation(a->binding.context.generation, b->binding.context.generation);
}


static bool same_storage(const TbSymbolRuntimeLocation_t *a, const TbSymbolRuntimeLocation_t *b)
{
    return a->prepared.identity == b->prepared.identity && a->binding.receipt == b->binding.receipt &&
           a->binding.context.process == b->binding.context.process &&
           a->binding.context.instance == b->binding.context.instance &&
           a->binding.context.instance_revision == b->binding.context.instance_revision &&
           a->binding.mapping_evidence == b->binding.mapping_evidence && a->address == b->address &&
           a->bytes == b->bytes &&
           a->binding.context.generation.session == b->binding.context.generation.session &&
           a->binding.context.generation.stop == b->binding.context.generation.stop;
}


static bool representation(const TbSymbolScalarSchema_t *schema, TbNativeWatchProof_t proof);


static bool current_sample(const TbNativeWatch_t *watch)
{
    TbSymbolPreparedView_t selection;
    TbSymbolRuntimeContext_t current;
    TbNativeWatchProof_t proof;
    return watch->view.fresh && watch->sample_images &&
           watch->sample_epoch == watch->epoch && watch->adapter.current &&
           tb_gdb_state(watch->gdb) == TB_GDB_STOPPED &&
           same_generation(watch->generation, tb_gdb_generation(watch->gdb)) &&
           tb_symbol_prepared_view(watch->fact, &selection) && watch->adapter.prepare &&
           watch->adapter.prepare(watch->adapter.user, &selection, TB_NATIVE_WATCH_READ, &proof) &&
           representation(selection.scalar, proof) && proof.representation == watch->representation &&
           proof.images == watch->sample_images && proof.binding.receipt == watch->sampled.binding.receipt &&
           watch->adapter.current(watch->adapter.user, &watch->sampled.binding, &current) &&
           same_generation(current.generation, watch->generation) &&
           current.process == watch->sampled.binding.context.process &&
           current.instance == watch->sampled.binding.context.instance &&
           current.instance_revision == watch->sampled.binding.context.instance_revision &&
           current.mappings_revision == watch->sampled.binding.context.mappings_revision &&
           current.target_revision == watch->sampled.binding.context.target_revision && current.stopped &&
           tb_symbol_runtime_image_current(watch->sample_images, &watch->sampled.binding, current);
}


TbNativeWatch_t *tb_native_watch_create(TbGdb_t *gdb, TbContext_t *context,
    TbSymbolPreparedFact_t *fact, TbNativeWatchAdapter_t adapter)
{
    TbSymbolPreparedView_t selection;
    TbSymbolBudget_t *account = tb_symbol_prepared_account(fact);
    if (!gdb || !context || !account || !tb_symbol_prepared_view(fact, &selection) ||
        selection.action != TB_SYMBOL_PREPARE_WATCH || selection.location.kind != TB_SYMBOL_PREPARE_DATA ||
        !tb_symbol_budget_reserve(account, sizeof(TbNativeWatch_t)))
        return NULL;

    TbNativeWatch_t *watch = calloc(1, sizeof(*watch));
    if (!watch || !tb_symbol_prepared_retain(fact)) {
        free(watch);
        (void)tb_symbol_budget_release(account, sizeof(TbNativeWatch_t));
        return NULL;
    }
    watch->gdb     = gdb;
    watch->context = context;
    watch->fact    = fact;
    watch->intent  = selection;
    watch->adapter = adapter;
    watch->epoch   = 1;
    watch->view.outcome = TB_SYMBOL_UNSUPPORTED;
    failure(watch, selection.scalar ? "Unread; explicit Read requires qualified runtime evidence."
                                   : "Exact intent retained; supported scalar representation unavailable.");
    if (selection.scalar) {
        static const char *const kinds[] = {"unsupported", "unsigned", "signed", "boolean",
                                           "enum", "pointer", "binary32 float", "binary64 float"};
        if (selection.scalar->kind == TB_SYMBOL_SCALAR_BINARY32 ||
            selection.scalar->kind == TB_SYMBOL_SCALAR_BINARY64)
            (void)snprintf(watch->view.type, sizeof(watch->view.type), "%s", kinds[selection.scalar->kind]);
        else
            (void)snprintf(watch->view.type, sizeof(watch->view.type), "%s %u-bit",
                           kinds[selection.scalar->kind], selection.scalar->bytes * 8);
    }

    return watch;
}


bool tb_native_watch_destroy(TbNativeWatch_t *watch)
{
    if (!watch)
        return true;
    if ((watch->pending || watch->complete) && tb_gdb_state(watch->gdb) != TB_GDB_DISCONNECTED)
        return false;
    tb_symbol_runtime_guard_destroy(watch->guard);
    tb_symbol_runtime_images_release(watch->sample_images);
    tb_symbol_runtime_images_release(watch->review_images);
    TbSymbolBudget_t *account = tb_symbol_prepared_account(watch->fact);
    tb_symbol_prepared_release(watch->fact);
    free(watch);
    (void)tb_symbol_budget_release(account, sizeof(TbNativeWatch_t));

    return true;
}


bool tb_native_watch_reset(TbNativeWatch_t *watch)
{
    if (!watch || ((watch->pending || watch->complete) &&
                   tb_gdb_state(watch->gdb) != TB_GDB_DISCONNECTED))
        return false;
    tb_symbol_runtime_guard_destroy(watch->guard);
    tb_symbol_runtime_images_release(watch->sample_images);
    tb_symbol_runtime_images_release(watch->review_images);
    watch->guard = NULL;
    watch->sample_images = watch->review_images = NULL;
    watch->pending = watch->requested = watch->complete = watch->write_finish = watch->write_owned = false;
    watch->unresolved = false;
    watch->adapter = (TbNativeWatchAdapter_t) {0};
    watch->active = (TbNativeWatchAdapter_t) {0};
    watch->proof = (TbNativeWatchProof_t) {0};
    if (watch->epoch != UINT64_MAX)
        ++watch->epoch;
    watch->view.fresh = watch->view.verified = watch->view.pending = false;
    watch->view.edit = TB_NATIVE_EDIT_NONE;
    watch->sample_epoch = 0;
    watch->representation = watch->review_representation = 0;
    failure(watch, "Exact native intent retained; new session requires fresh binding and explicit Read.");

    return true;
}


void tb_native_watch_adapter(TbNativeWatch_t *watch, TbNativeWatchAdapter_t adapter)
{
    if (!watch)
        return;
    if (watch->epoch == UINT64_MAX) {
        watch->adapter = (TbNativeWatchAdapter_t) {0};
        watch->active_epoch = 0;
        watch->view.fresh = false;
        return;
    }
    ++watch->epoch;
    watch->adapter = adapter;
    watch->view.fresh = false;
    if (watch->view.edit == TB_NATIVE_EDIT_REVIEW)
        watch->view.edit = TB_NATIVE_EDIT_NONE;
}


bool tb_native_watch_read(TbNativeWatch_t *watch)
{
    TbSymbolPreparedView_t selection;
    if (!watch || tb_native_watch_busy(watch) || watch->view.edit == TB_NATIVE_EDIT_REVIEW ||
        !tb_symbol_prepared_view(watch->fact, &selection) || !selection.scalar)
        return false;

    const TbContextSnapshot_t *snapshot = tb_context_snapshot(watch->context);
    if (tb_gdb_state(watch->gdb) != TB_GDB_STOPPED || !snapshot->ready || snapshot->stale ||
        !same_generation(snapshot->generation, tb_gdb_generation(watch->gdb)))
        return false;
    watch->requested_generation = tb_gdb_generation(watch->gdb);
    watch->requested_epoch = watch->epoch;
    watch->operation = watch->view.edit == TB_NATIVE_EDIT_ACKNOWLEDGED ||
                       watch->view.edit == TB_NATIVE_EDIT_UNCERTAIN
                           ? TB_NATIVE_WATCH_VERIFY : TB_NATIVE_WATCH_READ;
    watch->requested = true;
    watch->view.outcome = TB_SYMBOL_PENDING;
    watch->view.verified = false;

    return true;
}


bool tb_native_watch_format(TbNativeWatch_t *watch, unsigned base)
{
    TbSymbolPreparedView_t selection;
    if (!watch || (base != 0 && base != 2 && base != 8 && base != 10 && base != 16) ||
        !tb_symbol_prepared_view(watch->fact, &selection) ||
        (watch->view.raw_bytes && (!selection.scalar ||
            !tb_symbol_scalar_format(selection.scalar, watch->view.raw, watch->view.raw_bytes,
                                      base, watch->view.value, sizeof(watch->view.value)))))
        return false;
    watch->base = base;

    return true;
}


bool tb_native_watch_edit_begin(TbNativeWatch_t *watch)
{
    TbSymbolPreparedView_t selection;
    if (!watch || tb_native_watch_busy(watch) || !current_sample(watch) ||
        !tb_symbol_prepared_view(watch->fact, &selection) || !selection.scalar ||
        selection.scalar->read_only ||
        tb_context_write_blocked(watch->context) || watch->view.edit != TB_NATIVE_EDIT_NONE) {
        if (watch)
            failure(watch, "Review requires a fresh supported writable object and no unresolved mutation.");
        return false;
    }
    if (!tb_symbol_runtime_images_retain(watch->sample_images, tb_symbol_prepared_account(watch->fact)))
        return false;
    watch->review_images = watch->sample_images;
    const TbContextSnapshot_t *snapshot = tb_context_snapshot(watch->context);
    (void)snprintf(watch->review_thread, sizeof(watch->review_thread), "%s", snapshot->selected_thread);
    watch->review_frame = snapshot->selected.level;
    watch->review_thread_lifetime = tb_context_thread_lifetime(watch->context, snapshot->selected_thread);
    if (!watch->review_thread_lifetime) {
        tb_symbol_runtime_images_release(watch->review_images);
        watch->review_images = NULL;
        failure(watch, "Selected thread lifetime is unavailable; no edit review established.");
        return false;
    }
    watch->reviewed              = watch->sampled;
    watch->review_representation = watch->representation;
    watch->view.edit             = TB_NATIVE_EDIT_REVIEW;
    watch->view.error[0]         = 0;

    return true;
}


bool tb_native_watch_edit_apply(TbNativeWatch_t *watch, const char *input)
{
    TbSymbolPreparedView_t selection;
    if (!watch || watch->view.edit != TB_NATIVE_EDIT_REVIEW || tb_native_watch_busy(watch) ||
        !current_sample(watch) || !tb_symbol_prepared_view(watch->fact, &selection) || !selection.scalar ||
        selection.scalar->read_only || !tb_symbol_scalar_encode(selection.scalar, input, watch->desired)) {
        if (watch)
            failure(watch, "Value is not representable, or the reviewed object/context expired.");
        return false;
    }
    watch->requested_generation = tb_gdb_generation(watch->gdb);
    watch->requested_epoch = watch->epoch;
    watch->operation = TB_NATIVE_WATCH_WRITE;
    watch->requested = true;
    watch->view.outcome = TB_SYMBOL_PENDING;
    watch->view.verified = false;

    return true;
}


void tb_native_watch_edit_cancel(TbNativeWatch_t *watch)
{
    if (watch && !watch->pending && watch->view.edit == TB_NATIVE_EDIT_REVIEW) {
        watch->requested = false;
        watch->view.edit = TB_NATIVE_EDIT_NONE;
        tb_symbol_runtime_images_release(watch->review_images);
        watch->review_images = NULL;
    }
}


bool tb_native_watch_edit_reconcile(TbNativeWatch_t *watch)
{
    if (!watch || watch->view.edit != TB_NATIVE_EDIT_UNCERTAIN || watch->unresolved ||
        !watch->view.verified || !current_sample(watch) ||
        !same_storage(&watch->reviewed, &watch->sampled) ||
        watch->review_images != watch->sample_images ||
        !tb_context_lifetime_live(watch->context, watch->review_thread_lifetime) ||
        !tb_context_write_reconcile(watch->context, NATIVE_WATCH_WRITE))
        return false;
    watch->view.edit = TB_NATIVE_EDIT_NONE;
    tb_symbol_runtime_images_release(watch->review_images);
    watch->review_images = NULL;
    failure(watch, "Current bytes explicitly verified; review a new edit before writing again.");

    return true;
}


bool tb_native_watch_view(const TbNativeWatch_t *watch, TbNativeWatchView_t *view)
{
    if (!watch || !view)
        return false;
    *view = watch->view;
    TbSymbolPreparedView_t selection;
    if (!tb_symbol_prepared_view(watch->fact, &selection)) {
        view->raw_bytes = 0;
        view->fresh = false;
        view->value[0] = 0;
        (void)snprintf(view->type, sizeof(view->type), "Native evidence unavailable");
        (void)snprintf(view->error, sizeof(view->error),
                       "Exact intent retained; supporting metadata unavailable.");
        view->pending = tb_native_watch_busy(watch);
        return true;
    }
    view->fresh   = current_sample(watch);
    view->pending = tb_native_watch_busy(watch);

    return true;
}


uint64_t tb_native_watch_revision(const TbNativeWatch_t *watch)
{
    return watch ? watch->revision : 0;
}


const char *tb_native_watch_error(const TbNativeWatch_t *watch)
{
    return watch ? watch->view.error : "No native Watch.";
}


bool tb_native_watch_identity(const TbNativeWatch_t *watch, TbSymbolPreparedView_t *selection)
{
    if (!watch || !selection)
        return false;
    *selection = watch->intent;
    selection->scalar = NULL;

    return true;
}


bool tb_native_watch_busy(const TbNativeWatch_t *watch)
{
    return watch && (watch->requested || watch->pending || watch->complete);
}


bool tb_native_watch_inflight(const TbNativeWatch_t *watch)
{
    return watch && (watch->pending || watch->complete);
}


static bool authorized(void *context, const TbSymbolRuntimeLocation_t *location)
{
    TbNativeWatch_t *watch = context;
    const TbContextSnapshot_t *snapshot = tb_context_snapshot(watch->context);
    /* Our mutation reservation marks this snapshot stale before transmission.
     * Recheck its selected identity plus live generations, not that marker. */
    if (watch->epoch != watch->active_epoch || !watch->active.authorize ||
        !same_generation(location->binding.context.generation, tb_gdb_generation(watch->gdb)) ||
        tb_gdb_state(watch->gdb) != TB_GDB_STOPPED ||
        (watch->operation == TB_NATIVE_WATCH_WRITE &&
         (!watch->write_owned || !snapshot->ready ||
          strcmp(snapshot->selected_thread, watch->review_thread) != 0 ||
          snapshot->selected.level != watch->review_frame ||
          tb_context_thread_lifetime(watch->context, snapshot->selected_thread) !=
              watch->review_thread_lifetime ||
          !same_location(&watch->reviewed, location) ||
          watch->proof.representation != watch->review_representation)))
        return false;

    return watch->active.authorize(watch->active.user, location, watch->operation,
                                    watch->proof.representation);
}


static bool current(void *context, const TbSymbolRuntimeBinding_t *binding, TbSymbolRuntimeContext_t *stamp)
{
    TbNativeWatch_t *watch = context;
    return watch->active.current && watch->active.current(watch->active.user, binding, stamp);
}


static bool dispatch_guard(void *context)
{
    TbNativeWatch_t *watch = context;
    bool valid = tb_symbol_runtime_guard_check(watch->guard);
    if (!valid)
        watch->rejected = true;

    return valid;
}


static const TbMiValue_t *unique(const TbMiValue_t *fields, const char *name)
{
    const TbMiValue_t *found = NULL;
    for (const TbMiValue_t *field = fields; field; field = field->next) {
        if (field->name && !strcmp(field->name, name)) {
            if (found)
                return NULL;
            found = field;
        }
    }

    return found;
}


static int hex_digit(unsigned char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
           : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}


static bool address(const TbMiValue_t *field, uint64_t *value)
{
    if (!field || field->type != TB_MI_STRING || field->string.length < 3 ||
        field->string.data[0] != '0' || field->string.data[1] != 'x')
        return false;

    uint64_t result = 0;
    for (size_t i = 2; i < field->string.length; ++i) {
        int digit = hex_digit((unsigned char)field->string.data[i]);
        if (digit < 0 || result > (UINT64_MAX - (unsigned)digit) / 16)
            return false;
        result = result * 16 + (unsigned)digit;
    }
    *value = result;

    return true;
}


static bool bytes_reply(const TbNativeWatch_t *watch, const TbMiRecord_t *record,
                         unsigned char output[TB_SYMBOL_SCALAR_BYTES])
{
    const TbMiValue_t *list = unique(record->results, "memory");
    if (!list || list->type != TB_MI_LIST || !list->children ||
        !watch->location.bytes || watch->location.bytes > TB_SYMBOL_SCALAR_BYTES ||
        watch->location.address > UINT64_MAX - watch->location.bytes)
        return false;

    size_t copied = 0;
    size_t spans = 0;
    for (const TbMiValue_t *entry = list->children; entry; entry = entry->next) {
        uint64_t begin;
        uint64_t end;
        uint64_t offset;
        const TbMiValue_t *contents = unique(entry->children, "contents");
        if (++spans > TB_SYMBOL_SCALAR_BYTES || entry->type != TB_MI_TUPLE ||
            !address(unique(entry->children, "begin"), &begin) ||
            !address(unique(entry->children, "end"), &end) ||
            !address(unique(entry->children, "offset"), &offset) ||
            begin != watch->location.address + copied || offset != copied || end <= begin ||
            end - begin > watch->location.bytes - copied || !contents || contents->type != TB_MI_STRING ||
            contents->string.length != (end - begin) * 2)
            return false;
        for (size_t i = 0; i < contents->string.length; i += 2) {
            int high = hex_digit((unsigned char)contents->string.data[i]);
            int low  = hex_digit((unsigned char)contents->string.data[i + 1]);
            if (high < 0 || low < 0 || copied >= TB_SYMBOL_SCALAR_BYTES)
                return false;
            output[copied++] = (unsigned char)((unsigned)high * 16 + (unsigned)low);
        }
    }

    return copied == watch->location.bytes;
}


bool tb_native_watch_event(TbNativeWatch_t *watch, const TbGdbEvent_t *event)
{
    if (!watch || !event || !watch->pending || event->token != watch->token ||
        event->cookie != (watch->operation == TB_NATIVE_WATCH_WRITE
                          ? NATIVE_WATCH_WRITE : NATIVE_WATCH_READ) ||
        (event->kind != TB_GDB_REPLY && event->kind != TB_GDB_STALE && event->kind != TB_GDB_TIMEOUT &&
         event->kind != TB_GDB_CANCELLED))
        return false;

    watch->pending = false;
    watch->complete = true;
    watch->view.outcome = event->kind == TB_GDB_CANCELLED ? TB_SYMBOL_CANCELLED
                          : event->kind == TB_GDB_STALE ? TB_SYMBOL_STALE : TB_SYMBOL_OPERATIONAL_FAILURE;
    bool valid = event->kind == TB_GDB_REPLY && event->record && event->record->klass &&
                 event->record->kind == TB_MI_RESULT && !strcmp(event->record->klass, "done") &&
                 same_generation(event->generation, watch->location.binding.context.generation) &&
                 tb_symbol_runtime_guard_check(watch->guard);
    if (watch->operation == TB_NATIVE_WATCH_WRITE) {
        watch->write_finish = true;
        watch->unresolved = !event->record || !event->record->klass ||
                            (strcmp(event->record->klass, "done") != 0 &&
                             strcmp(event->record->klass, "error") != 0);
        watch->view.fresh = false;
        if (valid) {
            watch->completion = TB_WRITE_ACKNOWLEDGED;
            watch->view.outcome = TB_SYMBOL_SUCCESS;
            watch->view.edit = TB_NATIVE_EDIT_ACKNOWLEDGED;
            failure(watch, "Backend acknowledged; Read explicitly to verify exact object bytes.");
        } else if (watch->rejected && !event->record) {
            watch->completion = TB_WRITE_ACKNOWLEDGED;
            watch->view.edit = TB_NATIVE_EDIT_NONE;
            failure(watch, "Dispatch guard rejected the write before transmission; no retry.");
        } else {
            watch->completion = watch->unresolved ? TB_WRITE_UNRESOLVED : TB_WRITE_UNCERTAIN;
            watch->view.edit = TB_NATIVE_EDIT_UNCERTAIN;
            failure(watch, watch->unresolved
                ? "Write completion unresolved; session replacement required."
                : "Write uncertain; explicitly Read and reconcile before another edit.");
        }
        return true;
    }

    TbSymbolPreparedView_t selection;
    unsigned char bytes[TB_SYMBOL_SCALAR_BYTES] = {0};
    char formatted[sizeof(watch->view.value)];
    if (!valid || !tb_symbol_prepared_view(watch->fact, &selection) || !selection.scalar ||
        !bytes_reply(watch, event->record, bytes) ||
        !tb_symbol_scalar_format(selection.scalar, bytes, selection.scalar->bytes, watch->base,
                                  formatted, sizeof(formatted))) {
        watch->view.fresh = false;
        if (valid)
            watch->view.outcome = TB_SYMBOL_MALFORMED;
        failure(watch, "Read failed, became stale, or lacked exact complete byte coverage; no retry.");
        return true;
    }
    if (!tb_symbol_runtime_images_retain(watch->proof.images, tb_symbol_prepared_account(watch->fact))) {
        watch->view.fresh = false;
        watch->view.outcome = TB_SYMBOL_RESOURCE_FAILURE;
        failure(watch, "Runtime proof ownership unavailable; sample not published.");
        return true;
    }
    tb_symbol_runtime_images_release(watch->sample_images);
    watch->sample_images = watch->proof.images;
    watch->view.changed = watch->view.raw_bytes == selection.scalar->bytes &&
                          memcmp(watch->view.raw, bytes, selection.scalar->bytes) != 0;
    memcpy(watch->view.raw, bytes, sizeof(bytes));
    memcpy(watch->view.value, formatted, strlen(formatted) + 1);
    watch->view.raw_bytes = selection.scalar->bytes;
    watch->view.fresh = true;
    watch->view.outcome = TB_SYMBOL_SUCCESS;
    watch->generation = event->generation;
    watch->sampled = watch->location;
    watch->sample_epoch = watch->active_epoch;
    watch->representation = watch->proof.representation;
    watch->view.error[0] = 0;
    if (watch->revision != UINT64_MAX)
        ++watch->revision;
    if (watch->operation == TB_NATIVE_WATCH_VERIFY) {
        const TbContextSnapshot_t *snapshot = tb_context_snapshot(watch->context);
        if (!same_storage(&watch->reviewed, &watch->sampled) ||
            watch->review_images != watch->sample_images ||
            watch->review_representation != watch->representation ||
            strcmp(snapshot->selected_thread, watch->review_thread) != 0 ||
            snapshot->selected.level != watch->review_frame ||
            tb_context_thread_lifetime(watch->context, snapshot->selected_thread) !=
                watch->review_thread_lifetime) {
            failure(watch, "Sample retained; verification does not match the original write context.");
        } else {
            watch->view.verified = true;
            bool matched = memcmp(watch->desired, bytes, selection.scalar->bytes) == 0;
            failure(watch, matched ? "Explicit verification: bytes match the reviewed value."
                                   : "Explicit verification: bytes differ from the reviewed value.");
            if (watch->view.edit == TB_NATIVE_EDIT_ACKNOWLEDGED)
                watch->view.edit = TB_NATIVE_EDIT_NONE;
        }
    }

    return true;
}


static bool representation(const TbSymbolScalarSchema_t *schema, TbNativeWatchProof_t proof)
{
    if (!schema || !tb_symbol_scalar_schema(schema) || !proof.octets || !proof.representation)
        return false;
    if (schema->kind == TB_SYMBOL_SCALAR_BINARY32)
        return proof.ieee_binary32;
    if (schema->kind == TB_SYMBOL_SCALAR_BINARY64)
        return proof.ieee_binary64;
    if (schema->kind == TB_SYMBOL_SCALAR_POINTER)
        return proof.ordinary_pointer;
    if (schema->kind == TB_SYMBOL_SCALAR_SIGNED ||
        (schema->kind == TB_SYMBOL_SCALAR_ENUM && schema->enum_signed))
        return proof.twos_complement;

    return true;
}


const char *tb_native_watch_unavailable(const TbNativeWatch_t *watch)
{
    TbSymbolPreparedView_t selection;
    if (!watch || !tb_symbol_prepared_view(watch->fact, &selection))
        return "Exact native metadata evidence is unavailable; intent remains retained.";
    if (!selection.scalar)
        return "This exact definition has no supported complete scalar representation.";
    if (tb_native_watch_busy(watch))
        return "Wait for the current native Watch operation.";
    if (!watch->adapter.prepare || !watch->adapter.current || !watch->adapter.authorize)
        return "A qualified native representation and runtime mapping adapter is required.";
    TbNativeWatchProof_t proof;
    TbSymbolRuntimeLocation_t location;
    if (!watch->adapter.prepare(watch->adapter.user, &selection, TB_NATIVE_WATCH_READ, &proof) ||
        !representation(selection.scalar, proof) ||
        tb_symbol_runtime_resolve(watch->fact, proof.binding, proof.current, selection.scalar->bytes,
                                  &location) != TB_SYMBOL_SUCCESS ||
        !tb_symbol_runtime_image_current(proof.images, &proof.binding, proof.current))
        return "Current exact representation, unique instance or complete range evidence is unavailable.";

    return NULL;
}


void tb_native_watch_pump(TbNativeWatch_t *watch)
{
    if (!watch)
        return;
    if (watch->view.edit == TB_NATIVE_EDIT_REVIEW && !current_sample(watch)) {
        watch->requested = false;
        watch->view.edit = TB_NATIVE_EDIT_NONE;
        failure(watch, "Review expired with its exact context/evidence; review again before applying.");
    }
    if (watch->complete) {
        if (watch->write_finish) {
            tb_context_write_finish(watch->context, NATIVE_WATCH_WRITE, watch->completion);
            watch->write_finish = false;
            watch->write_owned = false;
        }
        tb_symbol_runtime_guard_destroy(watch->guard);
        watch->guard = NULL;
        watch->complete = false;
        if (watch->revision != UINT64_MAX)
            ++watch->revision;
    }
    if (watch->view.edit == TB_NATIVE_EDIT_NONE && watch->review_images) {
        tb_symbol_runtime_images_release(watch->review_images);
        watch->review_images = NULL;
    }
    if (watch->pending || !watch->requested)
        return;
    watch->requested = false;
    TbSymbolPreparedView_t selection;
    if (watch->requested_epoch != watch->epoch ||
        !same_generation(watch->requested_generation, tb_gdb_generation(watch->gdb)) ||
        !tb_symbol_prepared_view(watch->fact, &selection)) {
        watch->view.outcome = TB_SYMBOL_STALE;
        failure(watch, "Captured native intent, context or metadata evidence expired; no request sent.");
        return;
    }
    if (!selection.scalar || !watch->adapter.prepare || !watch->adapter.current ||
        !watch->adapter.authorize ||
        !watch->adapter.prepare(watch->adapter.user, &selection, watch->operation, &watch->proof) ||
        !representation(selection.scalar, watch->proof) ||
        tb_symbol_runtime_resolve(watch->fact, watch->proof.binding, watch->proof.current,
                                  selection.scalar->bytes, &watch->location) != TB_SYMBOL_SUCCESS ||
        !tb_symbol_runtime_image_current(watch->proof.images, &watch->proof.binding, watch->proof.current) ||
        watch->location.address > UINT64_MAX - watch->location.bytes) {
        watch->view.outcome = TB_SYMBOL_UNSUPPORTED;
        failure(watch,
                "Qualified exact representation, unique runtime mapping or complete footprint unavailable.");
        return;
    }
    watch->active = watch->adapter;
    watch->active_epoch = watch->epoch;
    watch->rejected = false;
    bool writing = watch->operation == TB_NATIVE_WATCH_WRITE;
    if (writing) {
        if (selection.scalar->read_only || !current_sample(watch) ||
            !same_location(&watch->reviewed, &watch->location) ||
            watch->review_images != watch->proof.images ||
            watch->review_representation != watch->proof.representation ||
            !tb_context_write_begin(watch->context, NATIVE_WATCH_WRITE)) {
            watch->view.edit = TB_NATIVE_EDIT_NONE;
            watch->view.outcome = TB_SYMBOL_STALE;
            failure(watch, "Write review expired or another mutation is pending; no write sent.");
            return;
        }
        watch->write_owned = true;
    }
    watch->guard = tb_symbol_runtime_guard_create(tb_symbol_prepared_account(watch->fact),
        watch->proof.images, watch->fact, watch->proof.binding, selection.scalar->bytes,
        current, authorized, watch);
    char start[32];
    char count[16];
    char contents[TB_SYMBOL_SCALAR_BYTES * 2 + 1];
    (void)snprintf(start, sizeof(start), "0x%llx", (unsigned long long)watch->location.address);
    (void)snprintf(count, sizeof(count), "%u", selection.scalar->bytes);
    for (size_t i = 0; i < selection.scalar->bytes; ++i)
        (void)snprintf(contents + i * 2, sizeof(contents) - i * 2, "%02x", watch->desired[i]);
    const char *args[] = {start, writing ? contents : count};
    if (!watch->guard || !tb_gdb_request_guarded(watch->gdb,
            writing ? "-data-write-memory-bytes" : "-data-read-memory-bytes", args, 2, TB_GDB_CONTEXT,
            writing ? NATIVE_WATCH_WRITE : NATIVE_WATCH_READ, 3000, &watch->token, dispatch_guard, watch)) {
        if (watch->write_owned) {
            tb_context_write_finish(watch->context, NATIVE_WATCH_WRITE, TB_WRITE_ACKNOWLEDGED);
            watch->write_owned = false;
            watch->view.edit = TB_NATIVE_EDIT_NONE;
        }
        watch->view.outcome = !watch->guard ? TB_SYMBOL_RESOURCE_FAILURE
                              : watch->rejected ? TB_SYMBOL_STALE : TB_SYMBOL_OPERATIONAL_FAILURE;
        tb_symbol_runtime_guard_destroy(watch->guard);
        watch->guard = NULL;
        failure(watch, "Request rejected before admission; no automatic retry.");
        return;
    }
    watch->pending = true;
    if (writing)
        watch->view.edit = TB_NATIVE_EDIT_PENDING;
}


TbSymbolPreparedFact_t *tb_native_watch_fact(TbNativeWatch_t *watch)
{
    TbSymbolPreparedView_t view;
    return watch && tb_symbol_prepared_view(watch->fact, &view) && tb_symbol_prepared_retain(watch->fact)
        ? watch->fact : NULL;
}
