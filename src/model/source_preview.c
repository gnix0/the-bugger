#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Bounded path ownership. */
#include "model/source_preview.h"
#include "model/code.h"
#include "symbol/protocol.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    TbSourcePreviewView_t   view;
    unsigned char          *raw;
    char                   *display;
    size_t                  display_bytes;
    TbSymbolEvidenceFact_t *support;
    size_t                 *offsets;
    size_t                  offsets_bytes;
    size_t                  allocation;
    bool                    hidden;
    char                    paths[];
} SourceSnapshot_t;

typedef enum {
    PREVIEW_ACQUIRE,
    PREVIEW_READ,
    PREVIEW_CHECK,
    PREVIEW_COUNT,
    PREVIEW_LINES,
    PREVIEW_DISPLAY_COUNT,
    PREVIEW_DISPLAY_COPY,
    PREVIEW_PUBLISH,
    PREVIEW_CLEANUP,
    PREVIEW_BLOCKED
} PreviewPhase_e;

typedef struct {
    SourceSnapshot_t         *candidate;
    TbSymbolArtifactLease_t  *primary;
    TbSymbolArtifactLease_t  *source;
    TbSymbolArtifactCapture_t capture;
    TbSymbolArtifactCleanup_t cleanup;
    TbSymbolSourceCheck_t     check;
    TbSymbolAcquireOffer_t    offer;
    TbSymbolWorkIdentity_t    work;
    uint64_t                  process;
    uint64_t                  context;
    uint64_t                  deadline;
    uint64_t                  content;
    TbSymbolHelperResult_t    result;
    uint32_t                  operation;
    size_t                    read;
    size_t                    requested;
    size_t                    copied;
    size_t                    cursor;
    size_t                    lines;
    size_t                    render_line;
    size_t                    render_column;
    size_t                    render_bytes;
    const unsigned char      *borrowed;
    PreviewPhase_e            phase;
    TbSymbolOutcome_e         outcome;
    bool                      outstanding;
    bool                      received;
    bool                      released;
    bool                      cancel_sent;
    bool                      offered;
    bool                      retained;
    bool                      cleanup_prepared;
    bool                      context_closed;
    bool                      published;
    unsigned char             receipt[56];
    unsigned char             arguments[2 * TB_CODE_PATH + 80];
} SourcePending_t;

struct tb_source_preview {
    TbSourcePreviewConfig_t config;
    SourceSnapshot_t       *published;
    SourcePending_t        *pending;
    TbSymbolOutcome_e       outcome;
    size_t                  allocation;
    bool                    shutting_down;
    char                    error[256];
    char                    root[];
};

static void *allocate(TbSymbolBudget_t *account, size_t bytes)
{
    if (!bytes || !tb_symbol_budget_reserve(account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(account, bytes);

    return result;
}


static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.revision == b.revision && a.content == b.content &&
           a.content_revision == b.content_revision && a.slot == b.slot &&
           a.backing.bytes == b.backing.bytes && a.backing.key.device == b.backing.key.device &&
           a.backing.key.inode == b.backing.key.inode;
}


static bool same_work(TbSymbolWorkIdentity_t a, TbSymbolWorkIdentity_t b)
{
    return a.request == b.request && a.consumer == b.consumer && a.revision == b.revision &&
           a.generation == b.generation;
}


static bool usable_path(const unsigned char *path, size_t bytes)
{
    if (!path || !bytes || bytes >= TB_CODE_PATH || path[0] != '/')
        return false;

    for (size_t i = 0; i < bytes; ++i) {
        if (!path[i] || path[i] == '\n' || path[i] == '\r')
            return false;
    }

    return true;
}


TbSourcePreview_t *tb_source_preview_create(TbSourcePreviewConfig_t config)
{
    if (!config.helper || !config.artifacts || !config.frontend || !config.construction ||
        !config.identities || !config.consumer || !config.root || !config.file_bytes ||
        config.file_bytes > INT64_MAX)
        return NULL;

    size_t bytes = strnlen(config.root, TB_CODE_PATH);
    if (!usable_path((const unsigned char *)config.root, bytes))
        return NULL;
    TbSymbolBudget_t *parent = config.construction;
    for (unsigned i = 0; parent && parent != config.frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != config.frontend || config.construction == config.frontend)
        return NULL;

    size_t             allocation = sizeof(TbSourcePreview_t) + bytes + 1;
    TbSourcePreview_t *owner      = allocate(config.frontend, allocation);
    if (!owner)
        return NULL;

    owner->config     = config;
    owner->allocation = allocation;
    owner->outcome    = TB_SYMBOL_SUCCESS;
    memcpy(owner->root, config.root, bytes + 1);
    owner->config.root = owner->root;

    return owner;
}


static void discard_snapshot(TbSourcePreview_t *owner, SourceSnapshot_t *snapshot)
{
    if (!snapshot)
        return;

    tb_symbol_evidence_release(snapshot->support);
    if (snapshot->raw) {
        free(snapshot->raw);
        (void)tb_symbol_budget_release(owner->config.frontend, snapshot->view.raw.bytes);
    }
    if (snapshot->display) {
        free(snapshot->display);
        (void)tb_symbol_budget_release(owner->config.frontend, snapshot->display_bytes);
    }
    if (snapshot->offsets) {
        free(snapshot->offsets);
        (void)tb_symbol_budget_release(owner->config.frontend, snapshot->offsets_bytes);
    }
    size_t allocation = snapshot->allocation;
    free(snapshot);
    (void)tb_symbol_budget_release(owner->config.frontend, allocation);
}


static void discard_pending(TbSourcePreview_t *owner)
{
    SourcePending_t *pending = owner->pending;
    tb_symbol_artifact_lease_release(pending->primary);
    tb_symbol_artifact_lease_release(pending->source);
    tb_symbol_source_check_discard(&pending->check);
    discard_snapshot(owner, pending->candidate);
    free(pending);
    (void)tb_symbol_budget_release(owner->config.construction, sizeof(*pending));
    owner->pending = NULL;
}


TbSymbolOutcome_e tb_source_preview_request(TbSourcePreview_t *owner, TbSourcePreviewRequest_t request)
{
    if (!owner || !request.local_path || !request.support || owner->shutting_down ||
        !tb_symbol_record_valid(&request.record) || request.record.kind != TB_SYMBOL_RECORD_DIE ||
        !tb_symbol_record_valid(&request.source.owner) || request.source.owner.kind != TB_SYMBOL_RECORD_DIE ||
        request.record.content_id != request.artifact.content ||
        request.source.owner.content_id != request.artifact.content || !request.source.has_line ||
        !request.source.line || request.source.line > INT_MAX)
        return TB_SYMBOL_UNSUPPORTED;
    if (owner->pending)
        return TB_SYMBOL_RESOURCE_FAILURE;

    size_t local_bytes = strnlen(request.local_path, TB_CODE_PATH);
    if (!usable_path((const unsigned char *)request.local_path, local_bytes) ||
        !usable_path(request.source.path.data, request.source.path.bytes))
        return TB_SYMBOL_UNSUPPORTED;

    TbSymbolEvidencePlan_t         plan;
    const TbSymbolEvidenceClaim_t *claims;
    size_t                         count;
    if (!tb_symbol_evidence_view(request.support, &plan, &claims, &count) ||
        !same_capture(plan.capture, request.artifact))
        return TB_SYMBOL_STALE;
    bool supported = false;
    for (size_t i = 0; i < count; ++i) {
        if (claims[i].kind == TB_SYMBOL_CLAIM_DWARF_SOURCE &&
            tb_symbol_record_equal(&claims[i].record, &request.record) &&
            (claims[i].coverage == TB_SYMBOL_CLAIM_COMPLETE || claims[i].coverage == TB_SYMBOL_CLAIM_PARTIAL))
            supported = true;
    }
    if (!supported)
        return TB_SYMBOL_UNSUPPORTED;

    TbSymbolArtifactInfo_t info;
    if (!tb_symbol_artifact_info(owner->config.artifacts, request.artifact.context, &info) ||
        info.state != TB_SYMBOL_ARTIFACT_RETAINED || info.revision != request.artifact.revision ||
        info.content != request.artifact.content ||
        info.content_revision != request.artifact.content_revision)
        return TB_SYMBOL_STALE;

    TbSymbolArtifactLease_t *lease =
        tb_symbol_artifact_lease(owner->config.artifacts, request.artifact.context);
    if (!lease)
        return TB_SYMBOL_RESOURCE_FAILURE;
    TbSymbolArtifactCapture_t capture;
    if (!tb_symbol_artifact_lease_capture(lease, &capture) || !same_capture(capture, request.artifact)) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_STALE;
    }

    SourcePending_t *pending = allocate(owner->config.construction, sizeof(*pending));
    if (!pending) {
        tb_symbol_artifact_lease_release(lease);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    pending->primary   = lease;
    size_t allocation  = sizeof(SourceSnapshot_t) + local_bytes + 1 + request.source.path.bytes + 1;
    pending->candidate = allocate(owner->config.frontend, allocation);
    owner->pending     = pending;
    if (!pending->candidate) {
        discard_pending(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    SourceSnapshot_t *snapshot = pending->candidate;
    snapshot->allocation       = allocation;
    if (!tb_symbol_evidence_retain(request.support)) {
        discard_pending(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    snapshot->support       = request.support;
    snapshot->view.artifact = capture;
    snapshot->view.record   = request.record;
    snapshot->view.source   = request.source;
    memcpy(snapshot->paths, request.local_path, local_bytes + 1);
    memcpy(snapshot->paths + local_bytes + 1, request.source.path.data, request.source.path.bytes);
    snapshot->view.local_path       = snapshot->paths;
    snapshot->view.source.path.data = (const unsigned char *)snapshot->paths + local_bytes + 1;
    snapshot->view.selected_line    = request.source.line;
    pending->context                = tb_symbol_artifact_prepare(owner->config.artifacts, snapshot->paths);
    if (!pending->context) {
        discard_pending(owner);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    owner->outcome  = TB_SYMBOL_PENDING;
    owner->error[0] = 0;

    return TB_SYMBOL_SUCCESS;
}


static void fail(TbSourcePreview_t *owner, TbSymbolOutcome_e outcome, const char *text)
{
    SourcePending_t *pending = owner->pending;
    if (pending && pending->outcome == TB_SYMBOL_PENDING)
        pending->outcome = outcome;
    if (owner->outcome == TB_SYMBOL_PENDING)
        owner->outcome = outcome;
    (void)snprintf(owner->error, sizeof(owner->error), "%s", text);
}


static bool submit(TbSourcePreview_t *owner, uint32_t operation, const uint64_t *words, size_t count,
                   const char *first, const char *second)
{
    SourcePending_t *pending = owner->pending;
    if (owner->config.identities->request == UINT64_MAX) {
        fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source request identity exhausted.");
        if (pending->phase == PREVIEW_CLEANUP)
            pending->phase = PREVIEW_BLOCKED;
        return false;
    }

    size_t cursor = 0;
    for (size_t i = 0; i < count; ++i) {
        tb_symbol_protocol_put(pending->arguments + cursor, words[i], 8);
        cursor += 8;
    }
    size_t left   = strlen(first) + 1;
    size_t right  = second ? strlen(second) + 1 : 0;
    size_t prefix = second ? 8 : 4;
    if (cursor > sizeof(pending->arguments) || prefix > sizeof(pending->arguments) - cursor ||
        left > sizeof(pending->arguments) - cursor - prefix ||
        right > sizeof(pending->arguments) - cursor - prefix - left) {
        fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source request does not fit the bounded path envelope.");
        if (pending->phase == PREVIEW_CLEANUP)
            pending->phase = PREVIEW_BLOCKED;
        return false;
    }
    tb_symbol_protocol_put(pending->arguments + cursor, left, 4);
    if (second)
        tb_symbol_protocol_put(pending->arguments + cursor + 4, right, 4);
    cursor += prefix;
    memcpy(pending->arguments + cursor, first, left);
    cursor += left;
    if (second) {
        memcpy(pending->arguments + cursor, second, right);
        cursor += right;
    }

    pending->work = (TbSymbolWorkIdentity_t) {
        .request    = ++owner->config.identities->request,
        .consumer   = owner->config.consumer,
        .revision   = pending->context,
        .generation = 1,
    };
    pending->process              = tb_symbol_helper_process_generation(owner->config.helper);
    pending->operation            = operation;
    pending->received             = false;
    pending->released             = false;
    pending->cancel_sent          = false;
    pending->copied               = 0;
    pending->result               = (TbSymbolHelperResult_t) {.descriptor = -1};
    bool                reading   = operation == TB_SYMBOL_OPERATION_BACKING_READ;
    TbSymbolAdmission_e admission = tb_symbol_helper_submit(
        owner->config.helper, &(TbSymbolHelperRequest_t) {
                                  .identity  = pending->work,
                                  .operation = operation,
                                  .priority  = reading ? TB_SYMBOL_INTERACTIVE : TB_SYMBOL_CONSTRUCTION,
                                  .heavy     = !reading,
                                  .arguments = pending->arguments,
                                  .length    = cursor,
                              });
    if (admission != TB_SYMBOL_ADMITTED) {
        fail(owner,
             admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
                 ? TB_SYMBOL_RESOURCE_FAILURE
                 : TB_SYMBOL_OPERATIONAL_FAILURE,
             admission == TB_SYMBOL_BUSY ? "Symbol Engine busy; Source request was not admitted."
                                         : "Source request could not be admitted.");
        if (pending->phase == PREVIEW_CLEANUP)
            pending->phase = PREVIEW_BLOCKED;
        return false;
    }
    pending->outstanding = true;

    return true;
}


bool tb_source_preview_receive(TbSourcePreview_t *owner, const TbSymbolWorkIdentity_t *identity,
                               TbSymbolHelperResult_t result)
{
    SourcePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !identity || !pending->outstanding || !same_work(*identity, pending->work))
        return false;
    if (pending->received)
        return true;

    bool reading = pending->operation == TB_SYMBOL_OPERATION_BACKING_READ;
    if (!reading && result.length <= sizeof(pending->receipt) && (!result.length || result.payload) &&
        !pending->borrowed) {
        pending->result            = result;
        pending->result.payload    = pending->receipt;
        pending->result.descriptor = -1;
        if (result.length)
            memcpy(pending->receipt, result.payload, result.length);
        if (result.descriptor >= 0 && pending->operation == TB_SYMBOL_OPERATION_ACQUIRE) {
            pending->result.descriptor = fcntl(result.descriptor, F_DUPFD_CLOEXEC, 3);
            if (pending->result.descriptor < 0) {
                pending->result.outcome      = TB_SYMBOL_RESOURCE_FAILURE;
                pending->result.system_error = errno;
            }
        } else if (result.descriptor >= 0) {
            pending->result.outcome = TB_SYMBOL_MALFORMED;
        }
    } else if (reading && result.outcome == TB_SYMBOL_SUCCESS && pending->outcome == TB_SYMBOL_PENDING &&
               result.worker_completed && result.descriptor < 0 && result.payload &&
               result.length == pending->requested) {
        if (pending->copied != result.length) {
            pending->borrowed = result.payload;
            return false;
        }
        pending->borrowed       = NULL;
        pending->result         = result;
        pending->result.payload = NULL;
    } else {
        pending->borrowed          = NULL;
        pending->result            = result;
        pending->result.payload    = NULL;
        pending->result.descriptor = -1;
        if (result.outcome == TB_SYMBOL_SUCCESS)
            pending->result.outcome = TB_SYMBOL_MALFORMED;
    }
    pending->received = true;

    return true;
}


bool tb_source_preview_released(TbSourcePreview_t *owner, const TbSymbolWorkIdentity_t *identity,
                                uint64_t process_generation)
{
    SourcePending_t *pending = owner ? owner->pending : NULL;
    if (!pending || !identity || !pending->outstanding || !pending->received ||
        !same_work(*identity, pending->work) || process_generation != pending->process)
        return false;

    pending->released = true;

    return true;
}


static void record_offer(TbSourcePreview_t *owner, TbSymbolAcquireOffer_t offer)
{
    SourcePending_t *pending  = owner->pending;
    pending->offered          = true;
    pending->offer            = offer;
    TbSymbolOutcome_e outcome = tb_symbol_artifact_offer(owner->config.artifacts, pending->context, offer);
    if (outcome != TB_SYMBOL_SUCCESS)
        fail(owner, outcome, "Source backing exceeds the available artifact admission budget.");
}


static void cleanup_begin(TbSourcePreview_t *owner)
{
    SourcePending_t *pending = owner->pending;
    tb_symbol_artifact_lease_release(pending->primary);
    pending->primary = NULL;
    tb_symbol_artifact_lease_release(pending->source);
    pending->source = NULL;
    if (pending->retained) {
        if (!pending->cleanup_prepared) {
            if (!pending->context_closed) {
                pending->context_closed = tb_symbol_artifact_close(owner->config.artifacts, pending->context);
            }
            if (!pending->context_closed ||
                !tb_symbol_artifact_evict(owner->config.artifacts, pending->content, &pending->cleanup)) {
                pending->phase = PREVIEW_BLOCKED;
                owner->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
                fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE, "Source backing cleanup could not be prepared.");
                return;
            }
        }
    } else if (!pending->cleanup_prepared &&
               !tb_symbol_artifact_abandon(owner->config.artifacts, pending->context)) {
        pending->phase = PREVIEW_BLOCKED;
        fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE, "Source acquisition ownership remains pending.");
        return;
    }
    pending->cleanup_prepared = true;
    pending->phase            = PREVIEW_CLEANUP;
}


static void acquired(TbSourcePreview_t *owner)
{
    SourcePending_t        *pending = owner->pending;
    TbSymbolHelperResult_t *result  = &pending->result;
    if (!result->worker_completed || result->length != 56 || result->descriptor < 0 || !pending->offered) {
        fail(owner, TB_SYMBOL_MALFORMED, "Source acquisition returned incomplete ownership evidence.");
        return;
    }

    TbSymbolAcquiredBytes_t bytes = {
        .bytes      = tb_symbol_protocol_get(result->payload, 8),
        .descriptor = result->descriptor,
        .key =
            {
                .device = tb_symbol_protocol_get(result->payload + 8, 8),
                .inode  = tb_symbol_protocol_get(result->payload + 16, 8),
            },
    };
    memcpy(bytes.digest, result->payload + 24, sizeof(bytes.digest));
    TbSymbolOutcome_e outcome = tb_symbol_artifact_accept(owner->config.artifacts, pending->context, &bytes);
    if (outcome != TB_SYMBOL_SUCCESS) {
        fail(owner, outcome, "Source backing protection or identity validation failed.");
        return;
    }
    result->descriptor = -1;
    if (!tb_symbol_artifact_publish(owner->config.artifacts, pending->context)) {
        fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE, "Source backing publication failed.");
        return;
    }
    pending->retained = true;
    TbSymbolArtifactInfo_t info;
    if (!tb_symbol_artifact_info(owner->config.artifacts, pending->context, &info)) {
        fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE, "Source retained identity unavailable.");
        return;
    }
    pending->content = info.content;
    pending->source  = tb_symbol_artifact_lease(owner->config.artifacts, pending->context);
    if (!pending->source || !tb_symbol_artifact_lease_capture(pending->source, &pending->capture)) {
        fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source backing lease unavailable.");
        return;
    }

    SourceSnapshot_t *snapshot = pending->candidate;
    size_t retained    = bytes.bytes < TB_CODE_SOURCE_BYTES ? (size_t)bytes.bytes : TB_CODE_SOURCE_BYTES;
    snapshot->view.raw = (TbSymbolSourceBytes_t) {
        .data     = snapshot->raw,
        .bytes    = retained,
        .identity = pending->capture.content,
        .revision = 1,
        .complete = bytes.bytes <= TB_CODE_SOURCE_BYTES,
    };
    pending->phase = PREVIEW_READ;
}


static void finish_job(TbSourcePreview_t *owner)
{
    SourcePending_t        *pending = owner->pending;
    TbSymbolHelperResult_t *result  = &pending->result;
    pending->outstanding            = false;
    if (pending->operation == TB_SYMBOL_OPERATION_ACQUIRE && !pending->offered &&
        (result->detail & TB_SYMBOL_DETAIL_HAS_KEY))
        record_offer(owner, (TbSymbolAcquireOffer_t) {.key = result->storage_key});

    if (pending->phase == PREVIEW_CLEANUP) {
        bool cleaned = false;
        if (result->outcome == TB_SYMBOL_SUCCESS && result->worker_completed && !result->length &&
            result->descriptor < 0) {
            cleaned = pending->retained
                          ? tb_symbol_artifact_backing_cleaned(owner->config.artifacts, pending->cleanup)
                          : tb_symbol_artifact_cleaned(owner->config.artifacts, pending->context,
                                                       pending->offered ? &pending->offer.key : NULL);
        }
        if (cleaned) {
            discard_pending(owner);
            return;
        }
        pending->phase = PREVIEW_BLOCKED;
        owner->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE,
             "Source cleanup failed; backing stays charged. Explicit retry required.");
    } else if (result->outcome != TB_SYMBOL_SUCCESS) {
        char message[256];
        (void)snprintf(message, sizeof(message),
                       "Source %s failed (outcome %u, errno %d, detail %u, %zu bytes%s). "
                       "Previous preview retained.",
                       pending->operation == TB_SYMBOL_OPERATION_ACQUIRE ? "acquisition" : "read",
                       result->outcome, result->system_error, result->detail, result->length,
                       result->worker_completed ? ", completed worker result"
                                                : ", no completed worker result");
        fail(owner, result->outcome, message);
    } else if (pending->outcome == TB_SYMBOL_PENDING) {
        if (pending->operation == TB_SYMBOL_OPERATION_ACQUIRE)
            acquired(owner);
        else
            pending->read += pending->requested;
    }
    if (result->descriptor >= 0) {
        (void)close(result->descriptor);
        result->descriptor = -1;
    }
    if (pending->outcome != TB_SYMBOL_PENDING && pending->phase != PREVIEW_BLOCKED)
        cleanup_begin(owner);
}


static void count_lines(TbSourcePreview_t *owner, bool fill)
{
    SourcePending_t  *pending  = owner->pending;
    SourceSnapshot_t *snapshot = pending->candidate;
    if (!snapshot || pending->cursor > snapshot->view.raw.bytes || pending->lines > TB_CODE_LINES) {
        fail(owner, TB_SYMBOL_MALFORMED, "Source line-construction ownership is invalid.");
        return;
    }
    size_t end   = snapshot->view.raw.bytes;
    size_t steps = end - pending->cursor;
    if (steps > 2048)
        steps = 2048;
    for (size_t i = 0; i < steps; ++i) {
        size_t cursor = pending->cursor++;
        if (snapshot->raw[cursor] != '\n' || cursor + 1 == end)
            continue;
        if (pending->lines == TB_CODE_LINES) {
            snapshot->view.line_limit = true;
            pending->cursor           = end;
            if (fill)
                snapshot->offsets[pending->lines] = cursor + 1;
            break;
        }
        if (fill)
            snapshot->offsets[pending->lines] = cursor + 1;
        ++pending->lines;
    }
    if (pending->cursor != end)
        return;

    if (!fill) {
        snapshot->view.lines    = pending->lines;
        snapshot->offsets_bytes = 2 * (pending->lines + 1) * sizeof(*snapshot->offsets);
        snapshot->offsets       = allocate(owner->config.frontend, snapshot->offsets_bytes);
        if (!snapshot->offsets) {
            fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source line index exceeds the frontend budget.");
            return;
        }
        pending->cursor = 0;
        pending->lines  = end ? 1 : 0;
        pending->phase  = PREVIEW_LINES;
    } else {
        if (!snapshot->view.line_limit)
            snapshot->offsets[pending->lines] = end;
        pending->cursor = 0;
        pending->phase  = PREVIEW_DISPLAY_COUNT;
    }
}


/* Reuse Source's established escaping, with at most 1024 raw bytes per action.
 * The prefix carries the current tab-stop remainder across fragments. Input and
 * output scratch borrow the charged, currently idle helper-argument buffer. */
static void display_step(TbSourcePreview_t *owner, bool fill)
{
    SourcePending_t  *pending  = owner->pending;
    SourceSnapshot_t *snapshot = pending->candidate;
    if (!snapshot || !snapshot->offsets || pending->render_line > snapshot->view.lines) {
        fail(owner, TB_SYMBOL_MALFORMED, "Source display-construction ownership is invalid.");
        return;
    }
    size_t end = snapshot->offsets[snapshot->view.lines];
    if (pending->cursor > end || end > snapshot->view.raw.bytes) {
        fail(owner, TB_SYMBOL_MALFORMED, "Source display span is invalid.");
        return;
    }
    size_t count = end - pending->cursor;
    if (count > 1024)
        count = 1024;
    const unsigned char *newline = count ? memchr(snapshot->raw + pending->cursor, '\n', count) : NULL;
    if (newline)
        count = (size_t)(newline - snapshot->raw - pending->cursor);
    size_t prefix = pending->render_column % 4;
    memset(pending->arguments, ' ', prefix);
    if (count)
        memcpy(pending->arguments + prefix, snapshot->raw + pending->cursor, count);
    char *text = (char *)pending->arguments + 1032;
    tb_code_safe(text, 4112, (const char *)pending->arguments, prefix + count);
    size_t bytes = strlen(text);
    if (bytes < prefix || bytes - prefix > SIZE_MAX - pending->render_bytes) {
        fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source display extent overflow.");
        return;
    }
    bytes -= prefix;
    if (fill) {
        if (!snapshot->display || pending->render_bytes > snapshot->display_bytes ||
            bytes > snapshot->display_bytes - pending->render_bytes) {
            fail(owner, TB_SYMBOL_MALFORMED, "Source display allocation coverage is invalid.");
            return;
        }
        memcpy(snapshot->display + pending->render_bytes, text + prefix, bytes);
    }
    pending->render_bytes  += bytes;
    pending->render_column += bytes;
    pending->cursor        += count;
    if (pending->render_column > snapshot->view.columns)
        snapshot->view.columns = pending->render_column;
    if (newline || (pending->cursor == end && pending->render_line < snapshot->view.lines)) {
        if (pending->render_bytes == SIZE_MAX || (fill && pending->render_bytes >= snapshot->display_bytes)) {
            fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source display terminator exceeds its extent.");
            return;
        }
        if (fill)
            snapshot->display[pending->render_bytes] = 0;
        ++pending->render_bytes;
        ++pending->render_line;
        if (fill)
            snapshot->offsets[snapshot->view.lines + 1 + pending->render_line] = pending->render_bytes;
        pending->render_column = 0;
        if (newline)
            ++pending->cursor;
    }
    if (pending->cursor != end)
        return;
    if (pending->render_line != snapshot->view.lines) {
        fail(owner, TB_SYMBOL_MALFORMED, "Source display line count changed.");
        return;
    }
    if (fill) {
        if (pending->render_bytes != snapshot->display_bytes)
            fail(owner, TB_SYMBOL_MALFORMED, "Source display extent changed.");
        else
            pending->phase = PREVIEW_PUBLISH;
        return;
    }
    snapshot->display_bytes = pending->render_bytes;
    if (snapshot->display_bytes) {
        snapshot->display = allocate(owner->config.frontend, snapshot->display_bytes);
        if (!snapshot->display) {
            fail(owner, TB_SYMBOL_RESOURCE_FAILURE, "Source escaped display exceeds the frontend budget.");
            return;
        }
    }
    pending->cursor        = 0;
    pending->render_bytes  = 0;
    pending->render_column = 0;
    pending->render_line   = 0;
    pending->phase         = snapshot->display_bytes ? PREVIEW_DISPLAY_COPY : PREVIEW_PUBLISH;
}


TbSymbolOutcome_e tb_source_preview_step(TbSourcePreview_t *owner)
{
    if (!owner)
        return TB_SYMBOL_MALFORMED;
    if (owner->published && !owner->published->view.historical && !owner->published->hidden &&
        !tb_symbol_evidence_current(owner->published->support)) {
        owner->published->hidden = true;
        if (!owner->pending) {
            owner->outcome = TB_SYMBOL_STALE;
            (void)snprintf(
                owner->error, sizeof(owner->error),
                "Source validation evidence expired or was withdrawn; dependent display is unavailable.");
        }
    }
    SourcePending_t *pending = owner->pending;
    if (!pending)
        return owner->outcome;
    if (pending->candidate && !tb_symbol_evidence_current(pending->candidate->support) &&
        pending->outcome == TB_SYMBOL_PENDING)
        fail(owner, TB_SYMBOL_STALE, "Source validation support changed before publication.");

    /* Carry the configured acquisition deadline across byte windows and local
     * correspondence/index construction; later progress never extends it. */
    if (pending->operation == TB_SYMBOL_OPERATION_ACQUIRE && pending->outstanding && !pending->deadline) {
        TbSymbolHelperTiming_t timing;
        if (tb_symbol_helper_timing(owner->config.helper, pending->work.request, &timing) && timing.serviced)
            pending->deadline = timing.operation_deadline_ns;
    }
    if (pending->deadline && !pending->published && pending->outcome == TB_SYMBOL_PENDING) {
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) < 0 ||
            (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec >= pending->deadline)
            fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE, "Source operation deadline expired.");
    }
    if (pending->primary && !tb_symbol_artifact_lease_current(pending->primary) &&
        pending->outcome == TB_SYMBOL_PENDING)
        fail(owner, TB_SYMBOL_STALE, "Source selection changed before publication.");
    if (pending->outstanding) {
        if (pending->operation == TB_SYMBOL_OPERATION_ACQUIRE && !pending->offered) {
            TbSymbolAcquireOffer_t offer;
            if (tb_symbol_helper_offer(owner->config.helper, pending->work, &offer)) {
                record_offer(owner, offer);
                size_t bytes =
                    offer.bytes < TB_CODE_SOURCE_BYTES ? (size_t)offer.bytes : TB_CODE_SOURCE_BYTES;
                if (pending->outcome == TB_SYMBOL_PENDING && !pending->candidate)
                    fail(owner, TB_SYMBOL_MALFORMED, "Source acquisition has no candidate owner.");
                if (pending->outcome == TB_SYMBOL_PENDING && bytes && pending->candidate) {
                    pending->candidate->raw            = allocate(owner->config.frontend, bytes);
                    pending->candidate->view.raw.bytes = bytes;
                    if (!pending->candidate->raw)
                        fail(owner, TB_SYMBOL_RESOURCE_FAILURE,
                             "Source raw-byte snapshot exceeds the frontend budget.");
                }
                if (pending->outcome == TB_SYMBOL_PENDING &&
                    !tb_symbol_helper_grant(owner->config.helper, pending->work, offer.bytes))
                    fail(owner, TB_SYMBOL_OPERATIONAL_FAILURE, "Source acquisition grant failed.");
            }
        }
        if (pending->outcome != TB_SYMBOL_PENDING && pending->phase != PREVIEW_CLEANUP &&
            !pending->cancel_sent) {
            (void)tb_symbol_helper_cancel(owner->config.helper, pending->work);
            pending->cancel_sent = true;
        }
        if (pending->borrowed && pending->outcome == TB_SYMBOL_PENDING) {
            SourceSnapshot_t *snapshot = pending->candidate;
            if (!snapshot || pending->copied > pending->requested ||
                pending->read > snapshot->view.raw.bytes ||
                pending->requested > snapshot->view.raw.bytes - pending->read) {
                fail(owner, TB_SYMBOL_MALFORMED, "Source byte-window coverage is invalid.");
            } else {
                size_t bytes = pending->requested - pending->copied;
                if (bytes > 2048)
                    bytes = 2048;
                memcpy(snapshot->raw + pending->read + pending->copied, pending->borrowed + pending->copied,
                       bytes);
                pending->copied += bytes;
            }
        }
        if (pending->received && pending->released)
            finish_job(owner);
        return owner->outcome;
    }
    if (pending->phase == PREVIEW_BLOCKED)
        return owner->outcome;
    if (pending->outcome != TB_SYMBOL_PENDING && pending->phase != PREVIEW_CLEANUP)
        cleanup_begin(owner);

    SourceSnapshot_t *snapshot = pending->candidate;
    if (!snapshot && pending->phase != PREVIEW_CLEANUP && pending->phase != PREVIEW_BLOCKED) {
        fail(owner, TB_SYMBOL_MALFORMED, "Source operation has no unpublished candidate owner.");
        cleanup_begin(owner);
        return owner->outcome;
    }
    switch (pending->phase) {
    case PREVIEW_ACQUIRE: {
        uint64_t words[] = {owner->config.file_bytes, pending->context, owner->config.root_key.device,
                            owner->config.root_key.inode};
        (void)submit(owner, TB_SYMBOL_OPERATION_ACQUIRE, words, 4, snapshot->paths, owner->root);
        break;
    }
    case PREVIEW_READ:
        if (pending->read == snapshot->view.raw.bytes) {
            snapshot->view.raw.data          = snapshot->raw;
            TbSymbolSourceFileView_t    file = {.md5_available = snapshot->view.source.md5_available};
            TbSymbolSourceCheckStatus_e status =
                tb_symbol_source_check_init(&pending->check, file, snapshot->view.raw,
                                            file.md5_available ? snapshot->view.source.md5 : NULL);
            if (status != TB_SYMBOL_SOURCE_CHECK_PENDING && status != TB_SYMBOL_SOURCE_CHECK_RECORDED)
                fail(owner, TB_SYMBOL_MALFORMED, "Source checksum context is invalid.");
            else
                pending->phase = PREVIEW_CHECK;
        } else {
            if (pending->read > snapshot->view.raw.bytes) {
                fail(owner, TB_SYMBOL_MALFORMED, "Source byte-window sequence is invalid.");
                break;
            }
            pending->requested = snapshot->view.raw.bytes - pending->read;
            if (pending->requested > TB_SYMBOL_FILE_WINDOW_BYTES)
                pending->requested = TB_SYMBOL_FILE_WINDOW_BYTES;
            uint64_t words[] = {pending->capture.backing.bytes,
                                pending->capture.slot,
                                owner->config.root_key.device,
                                owner->config.root_key.inode,
                                pending->capture.backing.key.device,
                                pending->capture.backing.key.inode,
                                pending->read,
                                pending->requested};
            (void)submit(owner, TB_SYMBOL_OPERATION_BACKING_READ, words, 8, owner->root, NULL);
        }
        break;
    case PREVIEW_CHECK: {
        TbSymbolSourceCheckStatus_e status =
            tb_symbol_source_check_step(&pending->check, snapshot->view.raw, 2048);
        if (status == TB_SYMBOL_SOURCE_CHECK_RECORDED || status == TB_SYMBOL_SOURCE_CHECK_MATCH ||
            status == TB_SYMBOL_SOURCE_CHECK_MISMATCH) {
            snapshot->view.correspondence = status;
            pending->lines                = snapshot->view.raw.bytes ? 1 : 0;
            pending->phase                = PREVIEW_COUNT;
        } else if (status != TB_SYMBOL_SOURCE_CHECK_PENDING) {
            fail(owner, TB_SYMBOL_MALFORMED, "Source byte correspondence check failed.");
        }
        break;
    }
    case PREVIEW_COUNT:
        count_lines(owner, false);
        break;
    case PREVIEW_LINES:
        count_lines(owner, true);
        break;
    case PREVIEW_DISPLAY_COUNT:
        display_step(owner, false);
        break;
    case PREVIEW_DISPLAY_COPY:
        display_step(owner, true);
        break;
    case PREVIEW_PUBLISH:
        discard_snapshot(owner, owner->published);
        owner->published   = snapshot;
        pending->candidate = NULL;
        pending->published = true;
        owner->outcome     = TB_SYMBOL_SUCCESS;
        cleanup_begin(owner);
        break;
    case PREVIEW_CLEANUP: {
        TbSymbolStorageKey_t key = pending->retained ? pending->cleanup.key : pending->offer.key;
        uint64_t words[]         = {pending->retained ? pending->cleanup.slot : pending->context,
                                    owner->config.root_key.device, owner->config.root_key.inode, key.device,
                                    key.inode};
        bool     keyed           = pending->retained || pending->offered;
        (void)submit(owner, keyed ? TB_SYMBOL_OPERATION_REMOVE_FILE : TB_SYMBOL_OPERATION_DISCARD_EMPTY,
                     words, keyed ? 5 : 3, owner->root, NULL);
        break;
    }
    case PREVIEW_BLOCKED:
        break;
    }

    return owner->outcome;
}


bool tb_source_preview_view(const TbSourcePreview_t *owner, TbSourcePreviewView_t *view)
{
    if (!owner || !view || !owner->published || owner->published->hidden ||
        (!owner->published->view.historical && !tb_symbol_evidence_current(owner->published->support)))
        return false;

    *view = owner->published->view;

    return true;
}


TbSymbolEvidenceFact_t *tb_source_preview_support(const TbSourcePreview_t *owner, uint64_t snapshot)
{
    TbSourcePreviewView_t view;
    if (!tb_source_preview_view(owner, &view) || view.historical || view.raw.identity != snapshot ||
        !tb_symbol_evidence_retain(owner->published->support))
        return NULL;

    return owner->published->support;
}


bool tb_source_preview_line(const TbSourcePreview_t *owner, size_t ordinal, TbSymbolMatchText_t *line)
{
    if (!owner || !line || !owner->published || owner->published->hidden ||
        (!owner->published->view.historical && !tb_symbol_evidence_current(owner->published->support)) ||
        ordinal >= owner->published->view.lines)
        return false;

    const SourceSnapshot_t *snapshot = owner->published;
    size_t                  start    = snapshot->offsets[ordinal];
    size_t                  end      = snapshot->offsets[ordinal + 1];
    if (start > end || end > snapshot->view.raw.bytes)
        return false;
    if (end > start && snapshot->raw[end - 1] == '\n')
        --end;
    *line = (TbSymbolMatchText_t) {
        .data  = snapshot->raw + start,
        .bytes = end - start,
    };

    return true;
}


bool tb_source_preview_text(const TbSourcePreview_t *owner, size_t ordinal, TbSymbolMatchText_t *line)
{
    TbSourcePreviewView_t view;
    if (!line || !tb_source_preview_view(owner, &view) || ordinal >= view.lines)
        return false;

    const SourceSnapshot_t *snapshot = owner->published;
    size_t                  start    = snapshot->offsets[view.lines + 1 + ordinal];
    size_t                  end      = snapshot->offsets[view.lines + 2 + ordinal];
    if (start >= end || end > snapshot->display_bytes || snapshot->display[end - 1])
        return false;
    *line = (TbSymbolMatchText_t) {
        .data  = (const unsigned char *)snapshot->display + start,
        .bytes = end - start - 1,
    };

    return true;
}


void tb_source_preview_cancel(TbSourcePreview_t *owner)
{
    if (owner && owner->pending && !owner->pending->published)
        fail(owner, TB_SYMBOL_CANCELLED, "Source preview cancelled; previous preview retained.");
}


void tb_source_preview_close(TbSourcePreview_t *owner, uint64_t context)
{
    if (!owner)
        return;

    if (owner->pending && owner->pending->candidate &&
        owner->pending->candidate->view.artifact.context == context)
        tb_source_preview_cancel(owner);
    if (owner->published && owner->published->view.artifact.context == context &&
        !owner->published->view.historical) {
        if (tb_symbol_evidence_current(owner->published->support))
            owner->published->view.historical = true;
        else
            owner->published->hidden = true;
        tb_symbol_evidence_release(owner->published->support);
        owner->published->support = NULL;
    }
}


void tb_source_preview_withdraw(TbSourcePreview_t *owner, uint64_t context)
{
    if (!owner)
        return;

    if (owner->pending && owner->pending->candidate &&
        owner->pending->candidate->view.artifact.context == context)
        fail(owner, TB_SYMBOL_MALFORMED, "Source metadata support was withdrawn.");
    if (owner->published && owner->published->view.artifact.context == context)
        owner->published->hidden = true;
}


bool tb_source_preview_retry_cleanup(TbSourcePreview_t *owner)
{
    if (!owner || !owner->pending || owner->pending->phase != PREVIEW_BLOCKED)
        return false;

    cleanup_begin(owner);

    return owner->pending->phase == PREVIEW_CLEANUP;
}


bool tb_source_preview_busy(const TbSourcePreview_t *owner)
{
    return owner && owner->pending;
}


const char *tb_source_preview_error(const TbSourcePreview_t *owner)
{
    return owner ? owner->error : "Source preview unavailable.";
}


void tb_source_preview_shutdown(TbSourcePreview_t *owner)
{
    if (owner) {
        owner->shutting_down = true;
        tb_source_preview_cancel(owner);
    }
}


bool tb_source_preview_destroy(TbSourcePreview_t *owner)
{
    if (!owner)
        return true;
    if (owner->pending)
        return false;

    discard_snapshot(owner, owner->published);
    TbSymbolBudget_t *account    = owner->config.frontend;
    size_t            allocation = owner->allocation;
    free(owner);
    (void)tb_symbol_budget_release(account, allocation);

    return true;
}
