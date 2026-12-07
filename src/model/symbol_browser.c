#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Monotonic ownership IDs. */
#include "model/symbol_browser.h"
#include "symbol/companion_receipt.h"
#include "symbol/companion_load.h"
#include "symbol/protocol.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum {
    BROWSER_MANAGEMENT_CONSUMER = 1,
    BROWSER_PANE_CONSUMER       = 2,
    BROWSER_DETAIL_CONSUMER     = BROWSER_PANE_CONSUMER + TB_SYMBOL_BROWSER_PANES,
    BROWSER_SOURCE_CONSUMER     = BROWSER_DETAIL_CONSUMER + TB_SYMBOL_BROWSER_PANES,
    BROWSER_PREPARE_CONSUMER    = BROWSER_SOURCE_CONSUMER + TB_SYMBOL_BROWSER_PANES,
    BROWSER_NATIVE_CONSUMER     = BROWSER_PREPARE_CONSUMER + TB_SYMBOL_BROWSER_PANES,
    BROWSER_COMPILED_CONSUMER   = BROWSER_NATIVE_CONSUMER + TB_SYMBOL_BROWSER_PANES,
    BROWSER_REPLY_BYTES         = TB_SYMBOL_COMPANION_RECEIPT_BYTES + 2 * TB_SYMBOL_COMPANION_PATH_BYTES,
    BROWSER_ARGUMENT_BYTES      = 2 * TB_SYMBOL_COMPANION_PATH_BYTES + 80
};

typedef struct browser_artifact {
    struct browser_artifact  *next;
    TbSymbolBrowserArtifact_t view;
    TbSymbolCatalogRecipe_t   recipe;
    TbSymbolCompanionFact_t  *fact;
    bool                      planned;
    TbSymbolArtifactCleanup_t cleanup;
    TbSymbolAcquireOffer_t    offer;
    uint64_t                  content;
    size_t                    allocation;
    bool                      offered;
    bool                      retained;
    bool                      registered;
    bool                      cleaning;
    bool                      cleanup_prepared;
    char                      origin[];
} BrowserArtifact_t;

typedef struct {
    TbSymbolQueryScope_t     *scope;
    TbSymbolMatchText_t      *recipes;
    size_t                    count;
    size_t                    cursor;
    size_t                    allocation;
    TbSymbolDiscoveryWindow_t query;
    TbSymbolOutcome_e         outcome;
    bool                      transferred;
    bool                      cancelling;
    unsigned char             name[TB_SYMBOL_BROWSER_TEXT];
    unsigned char             path[TB_SYMBOL_BROWSER_TEXT];
} BrowserSearch_t;

typedef struct {
    TbSymbolResults_t       *results;
    TbSymbolDetailResults_t *details;
    TbSourcePreview_t       *source;
    TbSymbolPrepareResults_t *preparation;
    TbSymbolNativeResults_t  *native;
    TbSymbolSourceResults_t  *compiled;
    TbSymbolOutcome_e         compiled_outcome;
    TbSymbolOutcome_e         native_outcome;
    TbSymbolOutcome_e         prepare_outcome;
    TbSymbolOutcome_e        source_outcome;
    TbSymbolOutcome_e        detail_outcome;
    BrowserSearch_t         *pending;
    BrowserSearch_t         *retired;
    TbSymbolOutcome_e        outcome;
    bool                     result_pending;
    bool                     retiring;
} BrowserPane_t;

typedef struct {
    TbSymbolWorkIdentity_t identity;
    uint64_t               process;
    uint32_t               operation;
    TbSymbolHelperResult_t result;
    bool                   outstanding;
    bool                   complete;
    bool                   released;
    bool                   cancel_sent;
    unsigned char          reply[BROWSER_REPLY_BYTES];
    unsigned char          arguments[BROWSER_ARGUMENT_BYTES];
} BrowserJob_t;

struct tb_symbol_browser {
    TbSymbolHelper_t                 *helper;
    TbSymbolArtifacts_t              *artifacts;
    TbSymbolBudget_t                 *frontend;
    TbSymbolBudget_t                  construction;
    TbSymbolBudget_t                  evidence_account;
    TbSymbolBudget_t                  prepared_account;
    TbSymbolPrepared_t               *prepared;
    TbSymbolRuntimeImages_t          *runtime_images;
    TbSymbolNativeProfiles_t         *native_profiles;
    tb_symbol_native_context_fn       native_current;
    void                             *native_user;
    uint64_t                          prepared_ids;
    TbSymbolResultIds_t               ids;
    TbSymbolEvidenceIds_t             evidence_ids;
    TbSymbolCompanionIds_t            companion_ids;
    TbSymbolFrontendLimits_t          limits;
    TbSymbolCompanions_t             *companions;
    TbSymbolEvidence_t               *evidence;
    TbSymbolQueryScopes_t            *scopes;
    BrowserArtifact_t                *first;
    BrowserArtifact_t                *active;
    BrowserPane_t                    *panes[TB_SYMBOL_BROWSER_PANES];
    TbSymbolArtifactLease_t          *lease;
    TbSymbolCompanionInspection_t    *inspection;
    TbSymbolCompanionInspectionPlan_t inspection_plan;
    BrowserJob_t                      job;
    TbSymbolCompanionLoad_t          *load;
    BrowserArtifact_t                *candidate;
    TbSymbolCompanionFact_t          *discovery_fact;
    TbSymbolCompanionPaths_t          paths;
    TbSymbolSourcePathText_t          roots[2];
    TbSymbolOutcome_e                 companion_outcome;
    bool                              load_job;
    bool                              load_offered;
    bool                              discovering;
    unsigned char                     candidate_path[TB_SYMBOL_COMPANION_PATH_BYTES];
    char                              discovery_root[TB_SYMBOL_COMPANION_PATH_BYTES];
    TbSymbolStorageKey_t              root_key;
    uint64_t                          file_bytes;
    size_t                            count;
    size_t                            pane_cursor;
    bool                              root_ready;
    bool                              root_blocked;
    bool                              shutting_down;
    char                              root[128];
    char                              status[256];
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


static void message(TbSymbolBrowser_t *browser, const char *text)
{
    (void)snprintf(browser->status, sizeof(browser->status), "%s", text);
}


static bool same_work(TbSymbolWorkIdentity_t a, TbSymbolWorkIdentity_t b)
{
    return a.request == b.request && a.consumer == b.consumer && a.revision == b.revision &&
           a.generation == b.generation;
}


static BrowserArtifact_t *find_artifact(const TbSymbolBrowser_t *browser, uint64_t context)
{
    for (BrowserArtifact_t *artifact = browser->first; artifact; artifact = artifact->next) {
        if (artifact->view.context == context)
            return artifact;
    }

    return NULL;
}


TbSymbolBrowser_t *tb_symbol_browser_create(TbSymbolHelper_t *helper, TbSymbolArtifacts_t *artifacts,
                                            TbSymbolBudget_t *frontend, uint64_t file_bytes)
{
    if (!helper || !artifacts || !frontend || !file_bytes || file_bytes > INT64_MAX)
        return NULL;

    TbSymbolBrowser_t *browser = allocate(frontend, sizeof(*browser));
    if (!browser)
        return NULL;

    browser->helper     = helper;
    browser->artifacts  = artifacts;
    browser->frontend   = frontend;
    browser->file_bytes = file_bytes;
    tb_symbol_frontend_limits_defaults(&browser->limits);
    bool accounts =
        tb_symbol_budget_init_child(&browser->construction, (size_t)16 * 1024 * 1024, frontend) &&
        tb_symbol_budget_init_child(&browser->evidence_account, (size_t)16 * 1024 * 1024, frontend) &&
        tb_symbol_budget_init_child(&browser->prepared_account, TB_SYMBOL_PREPARED_LIMIT, frontend);
    if (accounts) {
        browser->prepared = tb_symbol_prepared_create(frontend, &browser->prepared_account,
                                                       &browser->prepared_ids);
        browser->runtime_images = tb_symbol_runtime_images_create(frontend, &browser->prepared_account,
            TB_SYMBOL_RUNTIME_IMAGES, TB_SYMBOL_RUNTIME_SECTIONS, &browser->prepared_ids);
        browser->companions = tb_symbol_companions_create(artifacts, &browser->companion_ids,
                                                          (TbSymbolCompanionBudgets_t) {
                                                              .frontend     = frontend,
                                                              .evidence     = &browser->evidence_account,
                                                              .construction = &browser->construction,
                                                          },
                                                          browser->limits.companions);
        browser->evidence   = tb_symbol_evidence_create(artifacts, &browser->evidence_ids,
                                                        (TbSymbolEvidenceBudgets_t) {
                                                            .frontend     = frontend,
                                                            .evidence     = &browser->evidence_account,
                                                            .construction = &browser->construction,
                                                        },
                                                        browser->limits.evidence);
        if (browser->companions)
            browser->scopes = tb_symbol_query_scopes_create(artifacts, browser->companions, frontend,
                                                            browser->limits.scopes);
    }
    if (!browser->scopes || !browser->evidence || !browser->prepared || !browser->runtime_images) {
        (void)tb_symbol_runtime_images_destroy(browser->runtime_images);
        (void)tb_symbol_prepared_destroy(browser->prepared);
        (void)tb_symbol_query_scopes_destroy(browser->scopes);
        (void)tb_symbol_companions_destroy(browser->companions);
        (void)tb_symbol_evidence_destroy(browser->evidence);
        free(browser);
        (void)tb_symbol_budget_release(frontend, sizeof(*browser));
        return NULL;
    }

    message(browser, "Open an artifact explicitly; Search commits a query. No target access.");

    return browser;
}


static bool choose_root(TbSymbolBrowser_t *browser)
{
    if (browser->root[0])
        return true;

    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) || now.tv_sec < 0 || now.tv_nsec < 0)
        return false;

    int length = snprintf(browser->root, sizeof(browser->root), "/tmp/the-bugger-symbols-%lu-%ld-%llu-%lu",
                          (unsigned long)geteuid(), (long)getpid(), (unsigned long long)now.tv_sec,
                          (unsigned long)now.tv_nsec);

    return length > 0 && (size_t)length < sizeof(browser->root);
}


TbSymbolAdmission_e tb_symbol_browser_open(TbSymbolBrowser_t *browser, const char *path)
{
    if (!browser || !path || path[0] != '/' || browser->shutting_down)
        return TB_SYMBOL_INVALID;
    if (browser->active || browser->job.outstanding || browser->load || browser->discovering)
        return TB_SYMBOL_BUSY;
    if (browser->root_blocked || browser->count >= browser->limits.scopes.primaries)
        return TB_SYMBOL_NO_RESOURCE;

    size_t bytes = strnlen(path, TB_SYMBOL_COMPANION_PATH_BYTES);
    if (!bytes || bytes == TB_SYMBOL_COMPANION_PATH_BYTES)
        return TB_SYMBOL_INVALID;
    for (size_t i = 0; i < bytes; ++i) {
        if (path[i] == '\n' || path[i] == '\r')
            return TB_SYMBOL_INVALID;
    }

    TbSymbolHelperState_e state = tb_symbol_helper_state(browser->helper);
    if (state == TB_SYMBOL_HELPER_UNAVAILABLE || state == TB_SYMBOL_HELPER_STOPPING)
        return TB_SYMBOL_UNAVAILABLE;
    if (!choose_root(browser))
        return TB_SYMBOL_UNAVAILABLE;

    size_t             allocation = sizeof(BrowserArtifact_t) + bytes + 1;
    BrowserArtifact_t *artifact   = allocate(browser->frontend, allocation);
    if (!artifact)
        return TB_SYMBOL_NO_RESOURCE;

    if (state == TB_SYMBOL_HELPER_IDLE && !tb_symbol_helper_start(browser->helper, NULL)) {
        free(artifact);
        (void)tb_symbol_budget_release(browser->frontend, allocation);
        return TB_SYMBOL_UNAVAILABLE;
    }

    memcpy(artifact->origin, path, bytes + 1);
    artifact->view.origin = artifact->origin;
    artifact->allocation  = allocation;
    artifact->next        = browser->first;
    browser->first        = artifact;
    browser->active       = artifact;
    ++browser->count;
    message(browser, "Opening artifact in supervised helper...");

    return TB_SYMBOL_ADMITTED;
}


static void free_artifact(TbSymbolBrowser_t *browser, BrowserArtifact_t *artifact)
{
    BrowserArtifact_t **link = &browser->first;
    while (*link && *link != artifact)
        link = &(*link)->next;
    if (!*link)
        return;

    *link = artifact->next;
    if (browser->active == artifact)
        browser->active = NULL;

    if (artifact->view.outcome != TB_SYMBOL_PENDING && artifact->view.outcome != TB_SYMBOL_SUCCESS) {
        static const char *const reasons[] = {
            "pending", "ready", "unsupported", "cancelled", "stale", "resource exhausted",
            "malformed input", "operational failure"
        };
        unsigned outcome = (unsigned)artifact->view.outcome;
        (void)snprintf(browser->status, sizeof(browser->status), "Artifact Open %s (errno %d).",
                       outcome < sizeof(reasons) / sizeof(reasons[0]) ? reasons[outcome] : "failed",
                       artifact->view.system_error);
    } else if (artifact->retained) {
        message(browser, "Artifact closed; backing cleanup confirmed.");
    }

    tb_symbol_companion_fact_release(artifact->fact);
    size_t allocation = artifact->allocation;
    free(artifact);
    --browser->count;
    (void)tb_symbol_budget_release(browser->frontend, allocation);
}


static void cancel_scope(BrowserSearch_t *pane)
{
    if (!pane || !pane->scope || pane->transferred)
        return;

    tb_symbol_query_scope_cancel(pane->scope);
    pane->cancelling = true;
}


static void close_consumers(TbSymbolBrowser_t *browser, uint64_t context)
{
    for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
        BrowserPane_t *pane = browser->panes[i];
        if (!pane)
            continue;
        if (pane->pending && !pane->pending->transferred &&
            tb_symbol_query_scope_contains(pane->pending->scope, context))
            cancel_scope(pane->pending);
        tb_symbol_results_close_context(pane->results, context);
        tb_symbol_detail_results_close(pane->details, context);
        tb_symbol_prepare_results_close(pane->preparation, context);
        tb_symbol_native_results_close(pane->native, context);
        tb_symbol_source_results_close(pane->compiled, context);
        tb_source_preview_close(pane->source, context);
    }
}


bool tb_symbol_browser_close(TbSymbolBrowser_t *browser, uint64_t context)
{
    if (browser) {
        tb_symbol_native_profiles_close(browser->native_profiles, context);
        tb_symbol_runtime_images_close(browser->runtime_images, context);
    }
    if (!browser || !context)
        return false;

    BrowserArtifact_t *artifact = find_artifact(browser, context);
    if (!artifact || artifact->cleaning)
        return false;

    if (!artifact->view.primary) {
        (void)tb_symbol_browser_detach(browser, context);
        TbSymbolArtifactCapture_t    discovery_capture;
        TbSymbolCompanionInventory_t inventory;
        const char                  *origin;
        bool                         discovery_matches =
            browser->discovery_fact &&
            tb_symbol_companion_fact_view(browser->discovery_fact, &discovery_capture, &inventory, &origin) &&
            discovery_capture.context == context;
        if ((browser->candidate && browser->candidate->view.primary == context) || discovery_matches)
            tb_symbol_browser_cancel_companion(browser);
    } else {
        return tb_symbol_browser_detach(browser, artifact->view.primary) == TB_SYMBOL_SUCCESS;
    }
    close_consumers(browser, context);
    if (artifact->registered) {
        (void)tb_symbol_query_scope_unregister(browser->scopes, context);
        artifact->registered = false;
    }
    tb_symbol_companion_fact_release(artifact->fact);
    artifact->fact       = NULL;
    artifact->cleaning   = true;
    artifact->view.state = TB_SYMBOL_BROWSER_CLOSING;
    if (artifact->view.outcome == TB_SYMBOL_PENDING)
        artifact->view.outcome = TB_SYMBOL_CANCELLED;
    if (artifact->retained)
        (void)tb_symbol_artifact_close(browser->artifacts, context);

    return true;
}


void tb_symbol_browser_cancel_open(TbSymbolBrowser_t *browser)
{
    if (!browser || !browser->active || browser->active->view.state != TB_SYMBOL_BROWSER_OPENING)
        return;

    BrowserArtifact_t *artifact = browser->active;
    if (artifact->view.context) {
        (void)tb_symbol_browser_close(browser, artifact->view.context);
    } else {
        artifact->cleaning     = true;
        artifact->view.state   = TB_SYMBOL_BROWSER_CLOSING;
        artifact->view.outcome = TB_SYMBOL_CANCELLED;
    }
}


bool tb_symbol_browser_restart(TbSymbolBrowser_t *browser)
{
    return browser && !browser->shutting_down && !browser->job.outstanding &&
           tb_symbol_helper_start(browser->helper, NULL);
}


bool tb_symbol_browser_retry_cleanup(TbSymbolBrowser_t *browser, uint64_t context)
{
    BrowserArtifact_t *artifact = browser ? find_artifact(browser, context) : NULL;
    if (!artifact || artifact->view.state != TB_SYMBOL_BROWSER_BLOCKED || browser->active ||
        browser->job.outstanding || !browser->root_ready) {
        return false;
    }

    artifact->view.state = TB_SYMBOL_BROWSER_CLOSING;
    browser->active      = artifact;

    return true;
}


size_t tb_symbol_browser_count(const TbSymbolBrowser_t *browser)
{
    return browser ? browser->count : 0;
}


bool tb_symbol_browser_artifact(const TbSymbolBrowser_t *browser, size_t ordinal,
                                TbSymbolBrowserArtifact_t *view)
{
    if (!browser || !view)
        return false;

    BrowserArtifact_t *artifact = browser->first;
    while (artifact && ordinal) {
        artifact = artifact->next;
        --ordinal;
    }
    if (!artifact)
        return false;

    *view = artifact->view;
    TbSymbolArtifactInfo_t info;
    if (view->state == TB_SYMBOL_BROWSER_OPEN &&
        tb_symbol_artifact_info(browser->artifacts, view->context, &info) &&
        info.state == TB_SYMBOL_ARTIFACT_UNAVAILABLE) {
        view->state   = TB_SYMBOL_BROWSER_UNAVAILABLE;
        view->outcome = TB_SYMBOL_MALFORMED;
    }

    return true;
}


const char *tb_symbol_browser_storage(const TbSymbolBrowser_t *browser)
{
    return browser ? browser->root : "";
}


const char *tb_symbol_browser_status(const TbSymbolBrowser_t *browser)
{
    return browser ? browser->status : "Symbol Engine unavailable.";
}


static size_t arguments(BrowserJob_t *job, const uint64_t *words, size_t count, const char *first,
                        const char *second)
{
    size_t cursor = 0;
    for (size_t i = 0; i < count; ++i) {
        tb_symbol_protocol_put(job->arguments + cursor, words[i], 8);
        cursor += 8;
    }
    size_t left   = strlen(first) + 1;
    size_t right  = second ? strlen(second) + 1 : 0;
    size_t prefix = second ? 8 : 4;
    if (cursor > sizeof(job->arguments) || prefix > sizeof(job->arguments) - cursor ||
        left > sizeof(job->arguments) - cursor - prefix ||
        right > sizeof(job->arguments) - cursor - prefix - left) {
        return 0;
    }

    tb_symbol_protocol_put(job->arguments + cursor, left, 4);
    if (second)
        tb_symbol_protocol_put(job->arguments + cursor + 4, right, 4);
    cursor += prefix;
    memcpy(job->arguments + cursor, first, left);
    cursor += left;
    if (second) {
        memcpy(job->arguments + cursor, second, right);
        cursor += right;
    }

    return cursor;
}


static TbSymbolOutcome_e submit(TbSymbolBrowser_t *browser, uint32_t operation, const uint64_t *words,
                                size_t count, const char *first, const char *second)
{
    BrowserJob_t *job = &browser->job;
    if (job->outstanding || browser->ids.request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    memset(job, 0, sizeof(*job));
    job->result.descriptor = -1;
    job->identity          = (TbSymbolWorkIdentity_t) {
        .request    = ++browser->ids.request,
        .consumer   = BROWSER_MANAGEMENT_CONSUMER,
        .revision   = browser->active ? browser->active->view.context : 1,
        .generation = 1,
    };
    if (!job->identity.revision)
        job->identity.revision = 1;
    job->process   = tb_symbol_helper_process_generation(browser->helper);
    job->operation = operation;
    size_t length  = arguments(job, words, count, first, second);
    if (!length || !job->process)
        return TB_SYMBOL_MALFORMED;

    TbSymbolHelperRequest_t request = {
        .identity  = job->identity,
        .operation = operation,
        .priority  = TB_SYMBOL_CONSTRUCTION,
        .heavy     = true,
        .arguments = job->arguments,
        .length    = length,
    };
    TbSymbolAdmission_e admission = tb_symbol_helper_submit(browser->helper, &request);
    if (admission != TB_SYMBOL_ADMITTED) {
        job->result.outcome = admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
                                  ? TB_SYMBOL_RESOURCE_FAILURE
                                  : TB_SYMBOL_OPERATIONAL_FAILURE;
        job->complete       = true;
        job->released       = true;
        message(browser, admission == TB_SYMBOL_BUSY ? "Symbol Engine busy; operation was not admitted."
                                                     : "Symbol Engine could not admit the operation.");
    }
    job->outstanding = true;

    return TB_SYMBOL_PENDING;
}


bool tb_symbol_browser_receive(void *context, const TbSymbolWorkIdentity_t *identity,
                               TbSymbolHelperResult_t result)
{
    TbSymbolBrowser_t *browser = context;
    if (!browser || !identity)
        return false;
    if (identity->consumer >= BROWSER_PANE_CONSUMER &&
        identity->consumer < BROWSER_PANE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_PANE_CONSUMER];
        return pane && tb_symbol_results_receive(pane->results, identity, result);
    }

    if (identity->consumer >= BROWSER_DETAIL_CONSUMER &&
        identity->consumer < BROWSER_DETAIL_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_DETAIL_CONSUMER];
        return pane && tb_symbol_detail_results_receive(pane->details, identity, result);
    }
    if (identity->consumer >= BROWSER_SOURCE_CONSUMER &&
        identity->consumer < BROWSER_SOURCE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_SOURCE_CONSUMER];
        return pane && tb_source_preview_receive(pane->source, identity, result);
    }
    if (identity->consumer >= BROWSER_PREPARE_CONSUMER &&
        identity->consumer < BROWSER_PREPARE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_PREPARE_CONSUMER];
        return pane && tb_symbol_prepare_results_receive(pane->preparation, identity, result);
    }
    if (identity->consumer >= BROWSER_NATIVE_CONSUMER &&
        identity->consumer < BROWSER_NATIVE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_NATIVE_CONSUMER];
        return pane && tb_symbol_native_results_receive(pane->native, identity, result);
    }
    if (identity->consumer >= BROWSER_COMPILED_CONSUMER &&
        identity->consumer < BROWSER_COMPILED_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_COMPILED_CONSUMER];
        return pane && tb_symbol_source_results_receive(pane->compiled, identity, result);
    }
    BrowserJob_t *job = &browser->job;
    if (!job->outstanding || job->complete || !same_work(*identity, job->identity))
        return false;

    job->result            = result;
    job->result.payload    = job->reply;
    job->result.descriptor = -1;
    if (result.length > sizeof(job->reply) || (result.length && !result.payload)) {
        job->result.outcome = TB_SYMBOL_MALFORMED;
        job->result.length  = 0;
    } else {
        if (result.length)
            memcpy(job->reply, result.payload, result.length);
        if (result.descriptor >= 0) {
            job->result.descriptor = fcntl(result.descriptor, F_DUPFD_CLOEXEC, 3);
            if (job->result.descriptor < 0) {
                job->result.outcome      = TB_SYMBOL_RESOURCE_FAILURE;
                job->result.system_error = errno;
            }
        }
    }
    job->complete = true;

    return true;
}


bool tb_symbol_browser_released(void *context, const TbSymbolWorkIdentity_t *identity,
                                uint64_t process_generation)
{
    TbSymbolBrowser_t *browser = context;
    if (!browser || !identity)
        return false;
    if (identity->consumer >= BROWSER_PANE_CONSUMER &&
        identity->consumer < BROWSER_PANE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_PANE_CONSUMER];
        return pane && tb_symbol_results_released(pane->results, identity, process_generation);
    }

    if (identity->consumer >= BROWSER_DETAIL_CONSUMER &&
        identity->consumer < BROWSER_DETAIL_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_DETAIL_CONSUMER];
        return pane && tb_symbol_detail_results_released(pane->details, identity, process_generation);
    }
    if (identity->consumer >= BROWSER_SOURCE_CONSUMER &&
        identity->consumer < BROWSER_SOURCE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_SOURCE_CONSUMER];
        return pane && tb_source_preview_released(pane->source, identity, process_generation);
    }
    if (identity->consumer >= BROWSER_PREPARE_CONSUMER &&
        identity->consumer < BROWSER_PREPARE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_PREPARE_CONSUMER];
        return pane && tb_symbol_prepare_results_released(pane->preparation, identity, process_generation);
    }
    if (identity->consumer >= BROWSER_NATIVE_CONSUMER &&
        identity->consumer < BROWSER_NATIVE_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_NATIVE_CONSUMER];
        return pane && tb_symbol_native_results_released(pane->native, identity, process_generation);
    }
    if (identity->consumer >= BROWSER_COMPILED_CONSUMER &&
        identity->consumer < BROWSER_COMPILED_CONSUMER + TB_SYMBOL_BROWSER_PANES) {
        BrowserPane_t *pane = browser->panes[identity->consumer - BROWSER_COMPILED_CONSUMER];
        return pane && tb_symbol_source_results_released(pane->compiled, identity, process_generation);
    }
    BrowserJob_t *job = &browser->job;
    if (!job->outstanding || !job->complete || !same_work(*identity, job->identity) ||
        process_generation != job->process) {
        return false;
    }

    job->released = true;

    return true;
}


static void cleanup_begin(TbSymbolBrowser_t *browser, TbSymbolOutcome_e outcome, BrowserArtifact_t *artifact,
                          int system_error)
{
    if (!artifact->cleaning) {
        artifact->view.outcome      = outcome;
        artifact->view.system_error = system_error;
        if (artifact->view.context)
            (void)tb_symbol_browser_close(browser, artifact->view.context);
        else
            artifact->cleaning = true;
    }
    artifact->view.state = TB_SYMBOL_BROWSER_CLOSING;
    browser->active      = artifact;
}


static void record_offer(TbSymbolBrowser_t *browser, BrowserArtifact_t *artifact,
                         TbSymbolAcquireOffer_t offer)
{
    artifact->offered         = true;
    artifact->offer           = offer;
    TbSymbolOutcome_e outcome = tb_symbol_artifact_offer(browser->artifacts, artifact->view.context, offer);
    if (outcome != TB_SYMBOL_SUCCESS) {
        artifact->view.outcome = outcome;
        artifact->cleaning     = true;
        artifact->view.state   = TB_SYMBOL_BROWSER_CLOSING;
    }
}


static TbSymbolOutcome_e accept_artifact(TbSymbolBrowser_t *browser, BrowserArtifact_t *artifact,
                                         TbSymbolHelperResult_t *result)
{
    if (!result->worker_completed || !artifact->offered || result->length != 56 || result->descriptor < 0)
        return TB_SYMBOL_MALFORMED;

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
    TbSymbolOutcome_e outcome = tb_symbol_artifact_accept(browser->artifacts, artifact->view.context, &bytes);
    if (outcome != TB_SYMBOL_SUCCESS)
        return outcome;

    result->descriptor = -1;
    if (!tb_symbol_artifact_publish(browser->artifacts, artifact->view.context))
        return TB_SYMBOL_OPERATIONAL_FAILURE;

    artifact->retained = true;
    TbSymbolArtifactInfo_t info;
    if (!tb_symbol_artifact_info(browser->artifacts, artifact->view.context, &info))
        return TB_SYMBOL_OPERATIONAL_FAILURE;

    artifact->content    = info.content;
    artifact->view.bytes = bytes.bytes;

    return TB_SYMBOL_SUCCESS;
}


static void finish_companion_job(TbSymbolBrowser_t *browser);


static void finish_job(TbSymbolBrowser_t *browser)
{
    if (browser->load_job) {
        finish_companion_job(browser);
        return;
    }
    BrowserJob_t           *job       = &browser->job;
    BrowserArtifact_t      *artifact  = browser->active;
    TbSymbolHelperResult_t *result    = &job->result;
    TbSymbolOutcome_e       outcome   = result->outcome;
    uint32_t                operation = job->operation;
    job->outstanding                  = false;

    if (operation == TB_SYMBOL_OPERATION_CREATE_STORAGE) {
        bool identified = (result->detail & TB_SYMBOL_DETAIL_HAS_KEY) != 0;
        if (identified)
            browser->root_key = result->storage_key;
        if (outcome == TB_SYMBOL_SUCCESS && result->worker_completed && result->length == 16 &&
            result->descriptor < 0) {
            TbSymbolStorageKey_t key = {
                .device = tb_symbol_protocol_get(result->payload, 8),
                .inode  = tb_symbol_protocol_get(result->payload + 8, 8),
            };
            browser->root_ready   = !identified || (key.device == browser->root_key.device &&
                                                    key.inode == browser->root_key.inode);
            browser->root_key     = key;
            browser->root_blocked = !browser->root_ready;
        } else {
            browser->root_blocked =
                !result->worker_completed || identified || (result->detail & TB_SYMBOL_DETAIL_CREATED) != 0;
            (void)snprintf(browser->status, sizeof(browser->status),
                           "Artifact storage unavailable (outcome %u, errno %d, detail %u); namespace %s.",
                           outcome, result->system_error, result->detail, browser->root);
            if (artifact)
                free_artifact(browser, artifact);
            if (!browser->root_blocked)
                browser->root[0] = 0;
        }
    } else if (operation == TB_SYMBOL_OPERATION_REMOVE_STORAGE) {
        if (outcome == TB_SYMBOL_SUCCESS && result->worker_completed && !result->length &&
            result->descriptor < 0) {
            browser->root_ready = false;
            browser->root[0]    = 0;
        } else {
            browser->root_blocked = true;
            message(browser, "Artifact namespace cleanup failed; storage ownership remains pending.");
        }
    } else if (artifact) {
        if (operation == TB_SYMBOL_OPERATION_ACQUIRE) {
            if (!artifact->offered && (result->detail & TB_SYMBOL_DETAIL_HAS_KEY))
                record_offer(browser, artifact, (TbSymbolAcquireOffer_t) {.key = result->storage_key});
            if (outcome == TB_SYMBOL_SUCCESS && !artifact->cleaning)
                outcome = accept_artifact(browser, artifact, result);
            if (outcome != TB_SYMBOL_SUCCESS || artifact->cleaning) {
                cleanup_begin(browser, outcome, artifact, result->system_error);
            } else {
                browser->lease = tb_symbol_artifact_lease(browser->artifacts, artifact->view.context);
                if (!browser->lease)
                    cleanup_begin(browser, TB_SYMBOL_RESOURCE_FAILURE, artifact, 0);
            }
        } else if (operation == TB_SYMBOL_OPERATION_CATALOG_PLAN) {
            if (outcome == TB_SYMBOL_SUCCESS &&
                (!result->worker_completed || result->descriptor >= 0 ||
                 !tb_symbol_catalog_recipe_decode(result->payload, result->length, &artifact->recipe))) {
                outcome = TB_SYMBOL_MALFORMED;
            }
            tb_symbol_artifact_lease_release(browser->lease);
            browser->lease = NULL;
            if (outcome != TB_SYMBOL_SUCCESS || artifact->cleaning) {
                cleanup_begin(browser, outcome, artifact, result->system_error);
            } else {
                artifact->view.limitations = artifact->recipe.limitations;
                artifact->planned          = true;
            }
        } else if (operation == TB_SYMBOL_OPERATION_COMPANION_INSPECT) {
            if (!result->worker_completed || result->descriptor >= 0)
                outcome = TB_SYMBOL_MALFORMED;
            TbSymbolOutcome_e inspected =
                tb_symbol_companion_inspect_finish(browser->inspection, job->identity, job->process, outcome,
                                                   result->payload, result->length, &artifact->fact);
            browser->inspection = NULL;
            if (artifact->cleaning) {
                cleanup_begin(browser, artifact->view.outcome, artifact, 0);
            } else {
                outcome = tb_symbol_query_scope_register(browser->scopes, artifact->view.context);
                if (outcome != TB_SYMBOL_SUCCESS) {
                    cleanup_begin(browser, outcome, artifact, 0);
                } else {
                    artifact->registered   = true;
                    artifact->view.state   = TB_SYMBOL_BROWSER_OPEN;
                    artifact->view.outcome = TB_SYMBOL_SUCCESS;
                    browser->active        = NULL;
                    message(
                        browser,
                        inspected == TB_SYMBOL_SUCCESS
                            ? "Artifact open: exact retained bytes; source coherence unproven. "
                              "Search explicitly."
                            : "Artifact open; companion metadata unavailable. Search explicitly.");
                }
            }
        } else if (operation == TB_SYMBOL_OPERATION_REMOVE_FILE ||
                   operation == TB_SYMBOL_OPERATION_DISCARD_EMPTY) {
            bool cleaned = false;
            if (outcome == TB_SYMBOL_SUCCESS && result->worker_completed && !result->length &&
                result->descriptor < 0) {
                cleaned = artifact->retained
                              ? tb_symbol_artifact_backing_cleaned(browser->artifacts, artifact->cleanup)
                              : tb_symbol_artifact_cleaned(browser->artifacts, artifact->view.context,
                                                           artifact->offered ? &artifact->offer.key : NULL);
            }
            if (cleaned) {
                message(browser, "Artifact closed; backing cleanup confirmed.");
                free_artifact(browser, artifact);
            } else {
                artifact->view.state        = TB_SYMBOL_BROWSER_BLOCKED;
                artifact->view.system_error = result->system_error;
                browser->active             = NULL;
                message(browser,
                        "Artifact cleanup failed; backing remains charged. Explicit retry required.");
            }
        }
    }
    if (result->descriptor >= 0) {
        (void)close(result->descriptor);
        result->descriptor = -1;
    }
}


static TbSymbolOutcome_e manage_artifact(TbSymbolBrowser_t *browser)
{
    BrowserArtifact_t *artifact = browser->active;
    if (!artifact)
        return TB_SYMBOL_SUCCESS;
    if (artifact->cleaning && !artifact->view.context) {
        free_artifact(browser, artifact);
        return TB_SYMBOL_CANCELLED;
    }
    if (!browser->root_ready)
        return submit(browser, TB_SYMBOL_OPERATION_CREATE_STORAGE, NULL, 0, browser->root, NULL);

    if (artifact->cleaning) {
        tb_symbol_artifact_lease_release(browser->lease);
        browser->lease = NULL;
        if (!artifact->cleanup_prepared) {
            if (artifact->retained) {
                if (!tb_symbol_artifact_evict(browser->artifacts, artifact->content, &artifact->cleanup))
                    return TB_SYMBOL_PENDING;
            } else if (!tb_symbol_artifact_abandon(browser->artifacts, artifact->view.context)) {
                artifact->view.state = TB_SYMBOL_BROWSER_BLOCKED;
                browser->active      = NULL;
                return TB_SYMBOL_OPERATIONAL_FAILURE;
            }
            artifact->cleanup_prepared = true;
        }
        TbSymbolStorageKey_t key = artifact->retained ? artifact->cleanup.key : artifact->offer.key;
        uint64_t words[]         = {artifact->retained ? artifact->cleanup.slot : artifact->view.context,
                                    browser->root_key.device, browser->root_key.inode, key.device, key.inode};
        bool     keyed           = artifact->retained || artifact->offered;
        return submit(browser, keyed ? TB_SYMBOL_OPERATION_REMOVE_FILE : TB_SYMBOL_OPERATION_DISCARD_EMPTY,
                      words, keyed ? 5 : 3, browser->root, NULL);
    }

    if (!artifact->view.context) {
        artifact->view.context = tb_symbol_artifact_prepare(browser->artifacts, artifact->origin);
        if (!artifact->view.context) {
            free_artifact(browser, artifact);
            message(browser, "Artifact Open failed: allocation/admission resources exhausted.");
            return TB_SYMBOL_RESOURCE_FAILURE;
        }
        uint64_t words[] = {browser->file_bytes, artifact->view.context, browser->root_key.device,
                            browser->root_key.inode};
        return submit(browser, TB_SYMBOL_OPERATION_ACQUIRE, words, 4, artifact->origin, browser->root);
    }
    if (browser->lease) {
        TbSymbolArtifactCapture_t capture;
        if (!tb_symbol_artifact_lease_current(browser->lease) ||
            !tb_symbol_artifact_lease_capture(browser->lease, &capture)) {
            cleanup_begin(browser, TB_SYMBOL_STALE, artifact, 0);
            return TB_SYMBOL_STALE;
        }
        uint64_t words[] = {capture.backing.bytes,      capture.slot,
                            browser->root_key.device,   browser->root_key.inode,
                            capture.backing.key.device, capture.backing.key.inode};
        return submit(browser, TB_SYMBOL_OPERATION_CATALOG_PLAN, words, 6, browser->root, NULL);
    }

    if (browser->ids.request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;
    TbSymbolWorkIdentity_t identity = {
        .request    = browser->ids.request + 1,
        .consumer   = BROWSER_MANAGEMENT_CONSUMER,
        .revision   = artifact->view.context,
        .generation = 1,
    };
    uint64_t          process = tb_symbol_helper_process_generation(browser->helper);
    TbSymbolOutcome_e outcome =
        tb_symbol_companion_inspect_begin(browser->companions, artifact->view.context, identity, process,
                                          &browser->inspection_plan, &browser->inspection);
    if (outcome != TB_SYMBOL_SUCCESS) {
        cleanup_begin(browser, outcome, artifact, 0);
        return outcome;
    }
    TbSymbolArtifactCapture_t capture = browser->inspection_plan.capture;
    uint64_t                  words[] = {capture.backing.bytes,          capture.slot,
                                         browser->root_key.device,       browser->root_key.inode,
                                         capture.backing.key.device,     capture.backing.key.inode,
                                         TB_SYMBOL_COMPANION_PATH_BYTES, TB_SYMBOL_COMPANION_ID_BYTES};

    return submit(browser, TB_SYMBOL_OPERATION_COMPANION_INSPECT, words, 8, browser->root, NULL);
}


static bool complete_path(const char *path)
{
    if (!path || path[0] != '/')
        return false;
    size_t bytes = strnlen(path, TB_SYMBOL_COMPANION_PATH_BYTES);

    return bytes && bytes < TB_SYMBOL_COMPANION_PATH_BYTES && !memchr(path, '\r', bytes) &&
           !memchr(path, '\n', bytes);
}


static TbSymbolOutcome_e attach_candidate(TbSymbolBrowser_t *browser, BrowserArtifact_t *primary,
                                          const char *path, TbSymbolCompanionMatch_e method)
{
    if (!primary || primary->view.primary || primary->view.state != TB_SYMBOL_BROWSER_OPEN || !primary->fact)
        return TB_SYMBOL_STALE;
    if (!complete_path(path))
        return TB_SYMBOL_UNSUPPORTED;

    size_t             bytes      = strlen(path);
    size_t             allocation = sizeof(BrowserArtifact_t) + bytes + 1;
    BrowserArtifact_t *candidate  = allocate(browser->frontend, allocation);
    if (!candidate)
        return TB_SYMBOL_RESOURCE_FAILURE;

    memcpy(candidate->origin, path, bytes + 1);
    candidate->allocation   = allocation;
    candidate->view.origin  = candidate->origin;
    candidate->view.primary = primary->view.context;
    TbSymbolOutcome_e outcome =
        tb_symbol_companion_load_begin(browser->companions, primary->fact,
                                       (TbSymbolSourcePathText_t) {
                                           .data  = (const unsigned char *)candidate->origin,
                                           .bytes = bytes,
                                       },
                                       method,
                                       (TbSymbolCompanionStorage_t) {
                                           .path       = browser->root,
                                           .key        = browser->root_key,
                                           .file_bytes = browser->file_bytes,
                                       },
                                       &browser->load);
    if (outcome != TB_SYMBOL_SUCCESS) {
        free(candidate);
        (void)tb_symbol_budget_release(browser->frontend, allocation);
        return outcome;
    }
    browser->candidate         = candidate;
    browser->load_offered      = false;
    browser->companion_outcome = TB_SYMBOL_PENDING;
    message(browser, "Checking explicitly selected local debug companion...");

    return TB_SYMBOL_SUCCESS;
}


TbSymbolOutcome_e tb_symbol_browser_attach(TbSymbolBrowser_t *browser, uint64_t primary, const char *path,
                                           TbSymbolCompanionMatch_e method)
{
    if (!browser || browser->shutting_down || !browser->root_ready)
        return TB_SYMBOL_STALE;
    if (browser->active || browser->job.outstanding || browser->load || browser->discovering)
        return TB_SYMBOL_RESOURCE_FAILURE;

    return attach_candidate(browser, find_artifact(browser, primary), path, method);
}


TbSymbolOutcome_e tb_symbol_browser_discover(TbSymbolBrowser_t *browser, uint64_t primary, const char *root)
{
    if (!browser || browser->shutting_down || !browser->root_ready)
        return TB_SYMBOL_STALE;
    if (browser->active || browser->job.outstanding || browser->load || browser->discovering)
        return TB_SYMBOL_RESOURCE_FAILURE;
    if (root && !complete_path(root))
        return TB_SYMBOL_UNSUPPORTED;

    BrowserArtifact_t           *artifact = find_artifact(browser, primary);
    TbSymbolArtifactCapture_t    capture;
    TbSymbolCompanionInventory_t inventory;
    const char                  *origin;
    if (!artifact || artifact->view.primary || artifact->view.state != TB_SYMBOL_BROWSER_OPEN ||
        !tb_symbol_companion_fact_view(artifact->fact, &capture, &inventory, &origin) ||
        !tb_symbol_companion_fact_retain(artifact->fact))
        return TB_SYMBOL_STALE;

    browser->discovery_fact = artifact->fact;
    browser->roots[0]       = (TbSymbolSourcePathText_t) {
        .data  = (const unsigned char *)"/usr/lib/debug",
        .bytes = sizeof("/usr/lib/debug") - 1,
    };
    if (root) {
        memcpy(browser->discovery_root, root, strlen(root) + 1);
        browser->roots[1] = (TbSymbolSourcePathText_t) {
            .data  = (const unsigned char *)browser->discovery_root,
            .bytes = strlen(root),
        };
    }
    TbSymbolCompanionPathStatus_e status =
        tb_symbol_companion_paths_init(&browser->paths,
                                       (TbSymbolCompanionPathsRequest_t) {
                                           .origin =
                                               {
                                                   .data  = (const unsigned char *)origin,
                                                   .bytes = strlen(origin),
                                               },
                                           .debuglink =
                                               {
                                                   .data  = inventory.name,
                                                   .bytes = inventory.name_bytes,
                                               },
                                           .build_id =
                                               {
                                                   .data  = inventory.build_id,
                                                   .bytes = inventory.id_bytes,
                                               },
                                           .roots      = browser->roots,
                                           .root_count = root ? 2 : 1,
                                       },
                                       browser->candidate_path, sizeof(browser->candidate_path));
    if (status != TB_SYMBOL_COMPANION_PATH_PENDING) {
        tb_symbol_companion_fact_release(browser->discovery_fact);
        browser->discovery_fact = NULL;
        return TB_SYMBOL_UNSUPPORTED;
    }
    browser->discovering       = true;
    browser->companion_outcome = TB_SYMBOL_PENDING;
    message(browser, "Discovering local GNU debuglink/build-ID candidates in the selected roots...");

    return TB_SYMBOL_SUCCESS;
}


TbSymbolOutcome_e tb_symbol_browser_detach(TbSymbolBrowser_t *browser, uint64_t primary)
{
    if (!browser)
        return TB_SYMBOL_MALFORMED;
    BrowserArtifact_t *candidate = NULL;
    for (BrowserArtifact_t *artifact = browser->first; artifact; artifact = artifact->next) {
        if (artifact->view.primary == primary && !artifact->cleaning) {
            candidate = artifact;
            break;
        }
    }
    if (!candidate)
        return TB_SYMBOL_UNSUPPORTED;

    TbSymbolCompanionRetired_t retired;
    close_consumers(browser, primary);
    close_consumers(browser, candidate->view.context);
    TbSymbolOutcome_e outcome = tb_symbol_companion_detach(browser->companions, primary, &retired);
    if (outcome == TB_SYMBOL_SUCCESS) {
        candidate->cleaning   = true;
        candidate->view.state = TB_SYMBOL_BROWSER_CLOSING;
        message(browser, "Debug companion detached; previous captured searches are historical.");
    }

    return outcome;
}


void tb_symbol_browser_cancel_companion(TbSymbolBrowser_t *browser)
{
    if (!browser)
        return;
    if (browser->discovering) {
        browser->discovering = false;
        tb_symbol_companion_paths_discard(&browser->paths);
        tb_symbol_companion_fact_release(browser->discovery_fact);
        browser->discovery_fact = NULL;
    }
    if (browser->load)
        (void)tb_symbol_companion_load_cancel(browser->load);
    browser->companion_outcome = TB_SYMBOL_CANCELLED;
}


bool tb_symbol_browser_companion_retry(TbSymbolBrowser_t *browser)
{
    return browser && browser->load && tb_symbol_companion_load_retry_cleanup(browser->load);
}


TbSymbolOutcome_e tb_symbol_browser_companion_outcome(const TbSymbolBrowser_t *browser)
{
    return browser ? browser->companion_outcome : TB_SYMBOL_UNSUPPORTED;
}


static void finish_companion_job(TbSymbolBrowser_t *browser)
{
    BrowserJob_t *job = &browser->job;
    job->outstanding  = false;
    browser->load_job = false;
    if (job->operation == TB_SYMBOL_OPERATION_CATALOG_PLAN) {
        BrowserArtifact_t *candidate = browser->candidate;
        TbSymbolOutcome_e  outcome   = job->result.outcome;
        if (outcome == TB_SYMBOL_SUCCESS &&
            (!job->result.worker_completed || job->result.descriptor >= 0 ||
             !tb_symbol_catalog_recipe_decode(job->reply, job->result.length, &candidate->recipe)))
            outcome = TB_SYMBOL_MALFORMED;
        tb_symbol_artifact_lease_release(browser->lease);
        browser->lease = NULL;
        if (outcome == TB_SYMBOL_SUCCESS) {
            candidate->planned          = true;
            candidate->view.limitations = candidate->recipe.limitations;
        } else {
            browser->companion_outcome = outcome;
            (void)tb_symbol_companion_load_cancel(browser->load);
        }
    } else {
        (void)tb_symbol_companion_load_finish(browser->load, job->identity, job->process, &job->result);
    }
    if (job->result.descriptor >= 0) {
        (void)close(job->result.descriptor);
        job->result.descriptor = -1;
    }
}


static void companion_step(TbSymbolBrowser_t *browser)
{
    if (browser->load) {
        TbSymbolCompanionLoadInfo_t info      = tb_symbol_companion_load_info(browser->load);
        BrowserArtifact_t          *candidate = browser->candidate;
        if (info.phase == TB_SYMBOL_COMPANION_LOAD_READY) {
            if (!candidate->planned) {
                TbSymbolArtifactInfo_t artifact;
                if (!tb_symbol_artifact_info(browser->artifacts, info.candidate, &artifact)) {
                    (void)tb_symbol_companion_load_cancel(browser->load);
                    return;
                }
                candidate->view.context = info.candidate;
                candidate->view.bytes   = artifact.bytes;
                candidate->content      = artifact.content;
                browser->lease          = tb_symbol_artifact_lease(browser->artifacts, info.candidate);
                TbSymbolArtifactCapture_t capture;
                if (!browser->lease || !tb_symbol_artifact_lease_capture(browser->lease, &capture)) {
                    tb_symbol_artifact_lease_release(browser->lease);
                    browser->lease = NULL;
                    (void)tb_symbol_companion_load_cancel(browser->load);
                    return;
                }
                uint64_t words[] = {capture.backing.bytes,      capture.slot,
                                    browser->root_key.device,   browser->root_key.inode,
                                    capture.backing.key.device, capture.backing.key.inode};
                if (submit(browser, TB_SYMBOL_OPERATION_CATALOG_PLAN, words, 6, browser->root, NULL) ==
                    TB_SYMBOL_PENDING) {
                    browser->load_job = true;
                } else {
                    tb_symbol_artifact_lease_release(browser->lease);
                    browser->lease = NULL;
                    (void)tb_symbol_companion_load_cancel(browser->load);
                }
                return;
            }
            close_consumers(browser, info.primary);
            TbSymbolOutcome_e outcome = tb_symbol_companion_load_commit(browser->load);
            if (outcome == TB_SYMBOL_SUCCESS) {
                candidate->retained     = true;
                candidate->view.state   = TB_SYMBOL_BROWSER_OPEN;
                candidate->view.outcome = TB_SYMBOL_SUCCESS;
                candidate->next         = browser->first;
                browser->first          = candidate;
                ++browser->count;
                browser->candidate         = NULL;
                browser->companion_outcome = TB_SYMBOL_SUCCESS;
                message(browser,
                        "Debug companion attached. New Search captures both independent inventories.");
                tb_symbol_browser_cancel_companion(browser);
                browser->companion_outcome = TB_SYMBOL_SUCCESS;
            }
            return;
        }
        if (info.phase == TB_SYMBOL_COMPANION_LOAD_DONE) {
            (void)tb_symbol_companion_load_destroy(browser->load);
            browser->load = NULL;
            if (browser->candidate) {
                size_t allocation = browser->candidate->allocation;
                free(browser->candidate);
                browser->candidate = NULL;
                (void)tb_symbol_budget_release(browser->frontend, allocation);
                if (!browser->discovering) {
                    browser->companion_outcome = info.outcome;
                    (void)snprintf(
                        browser->status, sizeof(browser->status),
                        "Companion failed (outcome %u, relation %u, errno %d); primary remains open.",
                        info.outcome, info.relation, info.system_error);
                } else {
                    (void)tb_symbol_companion_paths_next(&browser->paths);
                }
            }
            return;
        }
        if (info.phase == TB_SYMBOL_COMPANION_LOAD_BLOCKED) {
            browser->companion_outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
            message(browser, "Companion cleanup blocked; backing stays charged. Explicit retry required.");
            return;
        }
        if (browser->ids.request == UINT64_MAX) {
            (void)tb_symbol_companion_load_cancel(browser->load);
            browser->companion_outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        BrowserJob_t *job = &browser->job;
        job->identity     = (TbSymbolWorkIdentity_t) {
            .request    = ++browser->ids.request,
            .consumer   = BROWSER_MANAGEMENT_CONSUMER,
            .revision   = info.candidate,
            .generation = 1,
        };
        job->process = tb_symbol_helper_process_generation(browser->helper);
        TbSymbolHelperRequest_t request;
        TbSymbolOutcome_e       outcome = tb_symbol_companion_load_request(
            browser->load, job->identity, job->process, job->arguments, sizeof(job->arguments), &request);
        if (outcome != TB_SYMBOL_SUCCESS)
            return;
        job->operation               = request.operation;
        job->complete                = false;
        job->released                = false;
        job->cancel_sent             = false;
        browser->load_offered        = false;
        TbSymbolAdmission_e admitted = tb_symbol_helper_submit(browser->helper, &request);
        if (admitted != TB_SYMBOL_ADMITTED) {
            TbSymbolHelperResult_t failure = {
                .outcome    = admitted == TB_SYMBOL_BUSY || admitted == TB_SYMBOL_NO_RESOURCE
                                  ? TB_SYMBOL_RESOURCE_FAILURE
                                  : TB_SYMBOL_OPERATIONAL_FAILURE,
                .descriptor = -1,
            };
            (void)tb_symbol_companion_load_finish(browser->load, job->identity, job->process, &failure);
            return;
        }
        job->outstanding  = true;
        browser->load_job = true;
        return;
    }
    if (browser->discovering) {
        TbSymbolArtifactCapture_t    capture;
        TbSymbolCompanionInventory_t inventory;
        const char                  *origin;
        if (!tb_symbol_companion_fact_view(browser->discovery_fact, &capture, &inventory, &origin)) {
            tb_symbol_browser_cancel_companion(browser);
            browser->companion_outcome = TB_SYMBOL_STALE;
            return;
        }
        TbSymbolCompanionPathStatus_e status = tb_symbol_companion_paths_step(&browser->paths, 256);
        if (status == TB_SYMBOL_COMPANION_PATH_READY) {
            TbSymbolCompanionPathView_t path;
            if (!tb_symbol_companion_paths_view(&browser->paths, &path))
                return;
            TbSymbolOutcome_e outcome = attach_candidate(
                browser, find_artifact(browser, capture.context), (const char *)path.path,
                path.kind == TB_SYMBOL_COMPANION_BUILD_ID ? TB_SYMBOL_COMPANION_BY_BUILD_ID
                                                          : TB_SYMBOL_COMPANION_BY_DEBUGLINK);
            if (outcome != TB_SYMBOL_SUCCESS) {
                tb_symbol_browser_cancel_companion(browser);
                browser->companion_outcome = outcome;
            }
        } else if (status != TB_SYMBOL_COMPANION_PATH_PENDING) {
            tb_symbol_browser_cancel_companion(browser);
            browser->companion_outcome = TB_SYMBOL_UNSUPPORTED;
            message(browser, "No matching admitted companion in the explicitly searched local locations.");
        }
    }
}


static BrowserPane_t *pane_owner(TbSymbolBrowser_t *browser, size_t ordinal)
{
    if (ordinal >= TB_SYMBOL_BROWSER_PANES)
        return NULL;
    if (browser->panes[ordinal])
        return browser->panes[ordinal]->retiring ? NULL : browser->panes[ordinal];

    BrowserPane_t *pane = allocate(browser->frontend, sizeof(*pane));
    if (!pane)
        return NULL;

    pane->results = tb_symbol_results_create((TbSymbolResultsConfig_t) {
        .helper       = browser->helper,
        .artifacts    = browser->artifacts,
        .evidence     = browser->evidence,
        .frontend     = browser->frontend,
        .construction = &browser->construction,
        .identities   = &browser->ids,
        .limits       = browser->limits.results,
        .consumer     = BROWSER_PANE_CONSUMER + ordinal,
    });
    if (!pane->results) {
        free(pane);
        (void)tb_symbol_budget_release(browser->frontend, sizeof(*pane));
        return NULL;
    }
    pane->outcome           = TB_SYMBOL_SUCCESS;
    browser->panes[ordinal] = pane;

    return pane;
}


TbSymbolOutcome_e tb_symbol_browser_search(TbSymbolBrowser_t *browser, size_t ordinal,
                                           TbSymbolBrowserSearch_t request)
{
    TbSymbolDiscoveryWindow_t query = request.filters;
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || browser->shutting_down ||
        query.name.text.bytes > TB_SYMBOL_BROWSER_TEXT || query.path.text.bytes > TB_SYMBOL_BROWSER_TEXT ||
        (query.name.text.bytes && !query.name.text.data) ||
        (query.path.text.bytes && !query.path.text.data)) {
        return TB_SYMBOL_MALFORMED;
    }
    if (!browser->root_ready || tb_symbol_helper_state(browser->helper) != TB_SYMBOL_HELPER_READY)
        return TB_SYMBOL_OPERATIONAL_FAILURE;
    if (browser->ids.request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    BrowserPane_t *pane = pane_owner(browser, ordinal);
    if (!pane || pane->retired)
        return TB_SYMBOL_RESOURCE_FAILURE;

    BrowserSearch_t *search = allocate(&browser->construction, sizeof(*search));
    if (!search)
        return TB_SYMBOL_RESOURCE_FAILURE;

    query.query = (TbSymbolWorkIdentity_t) {
        .request    = ++browser->ids.request,
        .consumer   = BROWSER_PANE_CONSUMER + ordinal,
        .revision   = 1,
        .generation = 1,
    };
    query.handle             = 1;
    query.process_generation = tb_symbol_helper_process_generation(browser->helper);
    query.begin              = 0;
    if (!tb_symbol_discovery_window_size(query)) {
        free(search);
        (void)tb_symbol_budget_release(&browser->construction, sizeof(*search));
        return TB_SYMBOL_MALFORMED;
    }
    TbSymbolOutcome_e outcome = tb_symbol_query_scope_begin(browser->scopes,
                                                            (TbSymbolQueryScopeRequest_t) {
                                                                .selected = request.selected,
                                                                .origin   = request.origin,
                                                                .identity = query.query,
                                                            },
                                                            &search->scope);
    if (outcome != TB_SYMBOL_SUCCESS) {
        free(search);
        (void)tb_symbol_budget_release(&browser->construction, sizeof(*search));
        return outcome;
    }
    if (query.name.text.bytes)
        memcpy(search->name, query.name.text.data, query.name.text.bytes);
    if (query.path.text.bytes)
        memcpy(search->path, query.path.text.data, query.path.text.bytes);
    query.name.text.data = query.name.text.bytes ? search->name : NULL;
    query.path.text.data = query.path.text.bytes ? search->path : NULL;
    search->query        = query;
    if (pane->pending) {
        cancel_scope(pane->pending);
        pane->retired             = pane->pending;
        pane->retired->cancelling = true;
    }
    tb_symbol_results_cancel(pane->results);
    pane->pending        = search;
    pane->outcome        = TB_SYMBOL_PENDING;
    pane->result_pending = false;

    return TB_SYMBOL_SUCCESS;
}


static bool discard_search(TbSymbolBrowser_t *browser, BrowserPane_t *pane, BrowserSearch_t *search)
{
    if (!search)
        return true;
    if (search->transferred && !tb_symbol_results_prepared(pane->results))
        return false;
    if (search->cursor) {
        TbSymbolMatchText_t *recipe = &search->recipes[--search->cursor];
        free((void *)recipe->data);
        (void)tb_symbol_budget_release(&browser->construction, recipe->bytes);
        return false;
    }
    if (search->scope && !search->transferred) {
        if (!tb_symbol_query_scope_discard(search->scope))
            return false;
        search->scope = NULL;
    }
    if (search->recipes) {
        free(search->recipes);
        (void)tb_symbol_budget_release(&browser->construction, search->allocation);
    }
    free(search);
    (void)tb_symbol_budget_release(&browser->construction, sizeof(*search));

    return true;
}


static TbSymbolDiscoveryBuild_t build_request(TbSymbolBrowser_t *browser, BrowserArtifact_t *artifact,
                                              TbSymbolCompanionOrigin_e origin,
                                              TbSymbolArtifactCapture_t capture, unsigned provenance)
{
    TbSymbolDiscoveryBuild_t build;
    tb_symbol_discovery_defaults(&build);
    build.handle      = 1;
    build.capture     = capture;
    build.root        = browser->root;
    build.root_key    = browser->root_key;
    build.origin      = origin;
    build.provenance  = provenance ? provenance : TB_SYMBOL_SEARCH_DWARF;
    build.origin_path = (TbSymbolMatchText_t) {
        .data  = (const unsigned char *)artifact->origin,
        .bytes = strlen(artifact->origin),
    };
    BrowserArtifact_t *primary =
        artifact->view.primary ? find_artifact(browser, artifact->view.primary) : artifact;
    if (!primary)
        return build;
    const char *last = strrchr(primary->origin, '/');
    if (last) {
        build.image_directory = (TbSymbolMatchText_t) {
            .data  = (const unsigned char *)primary->origin,
            .bytes = last == primary->origin ? 1 : (size_t)(last - primary->origin),
        };
    }
    if (build.provenance == TB_SYMBOL_SEARCH_DWARF) {
        build.string_section      = artifact->recipe.string_section;
        build.line_string_section = artifact->recipe.line_string_section;
        build.offset_section      = artifact->recipe.offset_section;
        build.line_section        = artifact->recipe.line_section;
        build.selections          = artifact->recipe.selections;
        build.selection_count     = artifact->recipe.selection_count;
        build.associations        = artifact->recipe.associations;
        build.association_count   = artifact->recipe.association_count;
    }

    return build;
}


static TbSymbolOutcome_e prepare_recipe(TbSymbolBrowser_t *browser, BrowserSearch_t *search)
{
    TbSymbolCompanionScopeMember_t member;
    if (!tb_symbol_query_scope_member(search->scope, search->cursor, &member))
        return TB_SYMBOL_STALE;

    BrowserArtifact_t *artifact = find_artifact(browser, member.capture.context);
    if (!artifact || artifact->view.state != TB_SYMBOL_BROWSER_OPEN)
        return TB_SYMBOL_STALE;

    TbSymbolDiscoveryBuild_t build =
        build_request(browser, artifact, member.origin, member.capture, search->query.provenance);
    size_t bytes = tb_symbol_discovery_build_size(build);
    if (!bytes)
        return TB_SYMBOL_UNSUPPORTED;

    unsigned char *encoded = allocate(&browser->construction, bytes);
    if (!encoded)
        return TB_SYMBOL_RESOURCE_FAILURE;
    if (!tb_symbol_discovery_build_encode(build, encoded, bytes)) {
        free(encoded);
        (void)tb_symbol_budget_release(&browser->construction, bytes);
        return TB_SYMBOL_MALFORMED;
    }
    search->recipes[search->cursor++] = (TbSymbolMatchText_t) {
        .data  = encoded,
        .bytes = bytes,
    };

    return TB_SYMBOL_PENDING;
}


static void pane_step(TbSymbolBrowser_t *browser, BrowserPane_t *pane)
{
    if (pane->source)
        pane->source_outcome = tb_source_preview_step(pane->source);
    if (pane->details)
        pane->detail_outcome = tb_symbol_detail_results_step(pane->details);
    if (pane->preparation)
        pane->prepare_outcome = tb_symbol_prepare_results_step(pane->preparation);
    if (pane->native)
        pane->native_outcome = tb_symbol_native_results_step(pane->native);
    if (pane->compiled)
        pane->compiled_outcome = tb_symbol_source_results_step(pane->compiled);
    if (!pane->results)
        return;
    TbSymbolOutcome_e outcome = tb_symbol_results_step(pane->results);
    if (pane->retired) {
        if (discard_search(browser, pane, pane->retired))
            pane->retired = NULL;
        return;
    }

    BrowserSearch_t *search = pane->pending;
    if (!search) {
        if (pane->result_pending) {
            pane->outcome = outcome;
            if (outcome != TB_SYMBOL_PENDING)
                pane->result_pending = false;
        }
        return;
    }
    if (search->transferred || search->cancelling) {
        if (discard_search(browser, pane, search))
            pane->pending = NULL;
        return;
    }
    outcome = tb_symbol_query_scope_step(search->scope);
    if (outcome == TB_SYMBOL_SUCCESS) {
        if (!search->recipes) {
            if (!tb_symbol_query_scope_count(search->scope, &search->count) ||
                search->count > browser->limits.results.members ||
                search->count > SIZE_MAX / sizeof(*search->recipes)) {
                outcome = TB_SYMBOL_RESOURCE_FAILURE;
            } else if (search->count) {
                search->allocation = search->count * sizeof(*search->recipes);
                search->recipes    = allocate(&browser->construction, search->allocation);
                if (!search->recipes)
                    outcome = TB_SYMBOL_RESOURCE_FAILURE;
            }
        }
        if (outcome == TB_SYMBOL_SUCCESS) {
            if (search->cursor < search->count) {
                outcome = prepare_recipe(browser, search);
            } else {
                outcome =
                    tb_symbol_results_commit(pane->results, search->scope, search->recipes, search->query);
                if (outcome == TB_SYMBOL_SUCCESS) {
                    search->transferred  = true;
                    pane->result_pending = true;
                    return;
                }
            }
        }
    }
    if (outcome != TB_SYMBOL_PENDING && outcome != TB_SYMBOL_SUCCESS) {
        pane->outcome = outcome;
        cancel_scope(search);
    }
}


TbSymbolOutcome_e tb_symbol_browser_navigate(TbSymbolBrowser_t *browser, size_t ordinal, uint64_t begin,
                                             bool reconstruct)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;
    if (!pane || pane->pending || pane->retired || browser->shutting_down)
        return TB_SYMBOL_STALE;

    TbSymbolOutcome_e outcome = tb_symbol_results_navigate(pane->results, begin, reconstruct);
    if (outcome == TB_SYMBOL_SUCCESS) {
        pane->outcome        = TB_SYMBOL_PENDING;
        pane->result_pending = true;
    }

    return outcome;
}


void tb_symbol_browser_cancel(TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;
    if (!pane)
        return;

    cancel_scope(pane->pending);
    tb_symbol_results_cancel(pane->results);
    tb_symbol_detail_results_cancel(pane->details);
    tb_symbol_prepare_results_cancel(pane->preparation);
    tb_symbol_native_results_cancel(pane->native);
    tb_symbol_source_results_cancel(pane->compiled);
    pane->outcome        = TB_SYMBOL_CANCELLED;
    pane->result_pending = false;
}


void tb_symbol_browser_retire_pane(TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;
    if (!pane)
        return;

    pane->retiring = true;
    cancel_scope(pane->pending);
    cancel_scope(pane->retired);
    (void)tb_symbol_results_close(pane->results);
    tb_symbol_detail_results_cancel(pane->details);
    tb_symbol_prepare_results_cancel(pane->preparation);
    tb_symbol_native_results_cancel(pane->native);
    tb_symbol_source_results_cancel(pane->compiled);
    tb_source_preview_shutdown(pane->source);
}


bool tb_symbol_browser_coverage(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                TbSymbolDiscoveryReceipt_t *receipt)
{
    size_t ordinal = position.pane;
    size_t member  = position.item;

    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_symbol_results_coverage(pane->results, member, receipt);
}


bool tb_symbol_browser_view(const TbSymbolBrowser_t *browser, size_t ordinal, TbSymbolMergedView_t *view,
                            bool *historical)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_symbol_results_view(pane->results, view, historical);
}


bool tb_symbol_browser_row(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                           size_t *member, TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row)
{
    size_t ordinal = position.pane;

    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_symbol_results_row(pane->results, position.item, member, scope, row);
}


static TbSymbolOutcome_e request_metadata(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
    bool preparing, TbSymbolPrepareAction_e action)
{
    size_t ordinal = position.pane;
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || browser->shutting_down)
        return TB_SYMBOL_MALFORMED;
    if (preparing && (action <= TB_SYMBOL_PREPARE_SOURCE || action > TB_SYMBOL_PREPARE_MEMORY))
        return TB_SYMBOL_UNSUPPORTED;

    BrowserPane_t       *pane = browser->panes[ordinal];
    TbSymbolMergedView_t view;
    TbSymbolWindowView_t scope;
    TbSymbolWindowRow_t  row;
    size_t               member;
    bool                 historical;
    if (!pane || !tb_symbol_browser_view(browser, ordinal, &view, &historical) || historical ||
        !tb_symbol_browser_row(browser, position, &member, &scope, &row))
        return TB_SYMBOL_STALE;

    BrowserArtifact_t *artifact = find_artifact(browser, scope.cursor.capture.context);
    if (!artifact || artifact->view.state != TB_SYMBOL_BROWSER_OPEN)
        return TB_SYMBOL_STALE;
    if ((pane->details && pane->detail_outcome == TB_SYMBOL_PENDING) ||
        tb_symbol_prepare_results_busy(pane->preparation) || tb_symbol_native_results_busy(pane->native) ||
        tb_symbol_source_results_busy(pane->compiled))
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolResultsConfig_t config = {
        .helper       = browser->helper,
        .artifacts    = browser->artifacts,
        .evidence     = browser->evidence,
        .frontend     = browser->frontend,
        .construction = &browser->construction,
        .identities   = &browser->ids,
        .consumer     = (preparing ? BROWSER_PREPARE_CONSUMER : BROWSER_DETAIL_CONSUMER) + ordinal
    };
    if (preparing && !pane->preparation)
        pane->preparation = tb_symbol_prepare_results_create(config, browser->prepared);
    if (!preparing && !pane->details)
        pane->details = tb_symbol_detail_results_create(config);
    if (preparing ? !pane->preparation : !pane->details)
        return TB_SYMBOL_RESOURCE_FAILURE;

    unsigned provenance = row.identity.kind == TB_SYMBOL_RECORD_DIE      ? TB_SYMBOL_SEARCH_DWARF
                          : row.identity.kind == TB_SYMBOL_RECORD_SYMTAB ? TB_SYMBOL_SEARCH_SYMTAB
                                                                         : TB_SYMBOL_SEARCH_DYNSYM;
    TbSymbolDiscoveryBuild_t build =
        build_request(browser, artifact, scope.cursor.origin, scope.cursor.capture, provenance);
    size_t bytes = tb_symbol_discovery_build_size(build);
    if (!bytes)
        return TB_SYMBOL_UNSUPPORTED;

    unsigned char *encoded = allocate(&browser->construction, bytes);
    if (!encoded)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolOutcome_e outcome = TB_SYMBOL_MALFORMED;
    if (tb_symbol_discovery_build_encode(build, encoded, bytes)) {
        TbSymbolMatchText_t recipe = {
            .data  = encoded,
            .bytes = bytes
        };
        outcome = preparing ? tb_symbol_prepare_results_request(pane->preparation, scope.cursor.capture,
                                  row.identity, recipe, action)
                            : tb_symbol_detail_results_request(pane->details, scope.cursor.capture,
                                  row.identity, recipe);
    }
    free(encoded);
    (void)tb_symbol_budget_release(&browser->construction, bytes);
    if (outcome == TB_SYMBOL_SUCCESS) {
        if (preparing)
            pane->prepare_outcome = TB_SYMBOL_PENDING;
        else
            pane->detail_outcome = TB_SYMBOL_PENDING;
    }

    return outcome;
}


TbSymbolOutcome_e tb_symbol_browser_details(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position)
{
    return request_metadata(browser, position, false, TB_SYMBOL_PREPARE_SOURCE);
}


TbSymbolRuntimeImages_t *tb_symbol_browser_runtime_images(TbSymbolBrowser_t *browser)
{
    return browser && !browser->shutting_down ? browser->runtime_images : NULL;
}


bool tb_symbol_browser_native_context(TbSymbolBrowser_t *browser, tb_symbol_native_context_fn current,
    void *user)
{
    if (!browser || browser->shutting_down || !current)
        return false;
    if (browser->native_profiles)
        return browser->native_current == current && browser->native_user == user;

    browser->native_profiles = tb_symbol_native_profiles_create((TbSymbolNativeProfilesConfig_t) {
        .artifacts    = browser->artifacts,
        .images       = browser->runtime_images,
        .prepared     = &browser->prepared_account,
        .construction = &browser->construction,
        .identities   = &browser->prepared_ids,
        .current      = current,
        .user         = user
    });
    if (!browser->native_profiles)
        return false;
    browser->native_current = current;
    browser->native_user = user;
    return true;
}


TbSymbolNativeProfiles_t *tb_symbol_browser_native_profiles(TbSymbolBrowser_t *browser)
{
    return browser ? browser->native_profiles : NULL;
}


TbSymbolOutcome_e tb_symbol_browser_bind_native(TbSymbolBrowser_t *browser, size_t ordinal,
    TbSymbolPreparedFact_t *fact)
{
    TbSymbolPreparedView_t selection;
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || browser->shutting_down || !browser->root_ready ||
        !browser->native_profiles || !tb_symbol_prepared_view(fact, &selection) ||
        selection.location.kind == TB_SYMBOL_PREPARE_RECORDED_SOURCE)
        return TB_SYMBOL_UNSUPPORTED;
    BrowserArtifact_t *artifact = find_artifact(browser, selection.capture.context);
    BrowserPane_t *pane = pane_owner(browser, ordinal);
    if (!artifact || artifact->view.state != TB_SYMBOL_BROWSER_OPEN || !pane || pane->retiring)
        return TB_SYMBOL_STALE;
    if ((pane->details && pane->detail_outcome == TB_SYMBOL_PENDING) ||
        tb_symbol_prepare_results_busy(pane->preparation) || tb_symbol_native_results_busy(pane->native) ||
        tb_symbol_source_results_busy(pane->compiled))
        return TB_SYMBOL_RESOURCE_FAILURE;

    if (!pane->native) {
        pane->native = tb_symbol_native_results_create((TbSymbolNativeResultsConfig_t) {
            .operation = {
                .helper       = browser->helper,
                .artifacts    = browser->artifacts,
                .evidence     = browser->evidence,
                .frontend     = browser->frontend,
                .construction = &browser->construction,
                .identities   = &browser->ids,
                .consumer     = BROWSER_NATIVE_CONSUMER + ordinal
            },
            .profiles = browser->native_profiles,
            .root     = browser->root,
            .root_key = browser->root_key
        });
        if (!pane->native)
            return TB_SYMBOL_RESOURCE_FAILURE;
    }
    TbSymbolOutcome_e outcome = tb_symbol_native_results_request(pane->native, (TbSymbolNativeBindRequest_t) {
        .capture = selection.capture,
        .section = selection.location.section
    });
    if (outcome == TB_SYMBOL_SUCCESS)
        pane->native_outcome = TB_SYMBOL_PENDING;
    return outcome;
}


TbSymbolOutcome_e tb_symbol_browser_bind_outcome(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || !browser->panes[ordinal] ||
        !browser->panes[ordinal]->native)
        return TB_SYMBOL_UNSUPPORTED;
    return browser->panes[ordinal]->native_outcome;
}


TbSymbolOutcome_e tb_symbol_browser_prepare(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
    TbSymbolPrepareAction_e action)
{
    return request_metadata(browser, position, true, action);
}


TbSymbolPreparedFact_t *tb_symbol_browser_prepared(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || !browser->panes[ordinal] ||
        browser->panes[ordinal]->retiring)
        return NULL;

    return tb_symbol_prepare_results_fact(browser->panes[ordinal]->preparation);
}


TbSymbolOutcome_e tb_symbol_browser_prepare_outcome(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    return browser && ordinal < TB_SYMBOL_BROWSER_PANES && browser->panes[ordinal] &&
           browser->panes[ordinal]->preparation ? browser->panes[ordinal]->prepare_outcome
                                               : TB_SYMBOL_UNSUPPORTED;
}


TbSymbolOutcome_e tb_symbol_browser_prepare_preview(TbSymbolBrowser_t *browser, size_t pane,
    uint64_t snapshot, TbSymbolPreparedFact_t **fact)
{
    TbSourcePreviewView_t preview;
    if (!browser || !fact || pane >= TB_SYMBOL_BROWSER_PANES || !browser->panes[pane] ||
        !tb_symbol_browser_source_view(browser, pane, &preview) || preview.historical ||
        preview.raw.identity != snapshot || !preview.source.path.data || !preview.source.path.bytes ||
        preview.source.path.bytes >= 4096 || memchr(preview.source.path.data, 0, preview.source.path.bytes))
        return TB_SYMBOL_STALE;

    TbSymbolEvidenceFact_t *support = tb_source_preview_support(browser->panes[pane]->source, snapshot);
    if (!support)
        return TB_SYMBOL_STALE;

    char path[4096];
    memcpy(path, preview.source.path.data, preview.source.path.bytes);
    path[preview.source.path.bytes] = 0;
    TbSymbolOutcome_e outcome = tb_symbol_prepared_publish(browser->prepared, (TbSymbolPreparedRequest_t) {
        .location = {
            .record            = preview.record,
            .source_record     = preview.source.owner,
            .kind              = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
            .line              = preview.selected_line,
            .source_derivation = preview.source.derivation,
            .path              = path
        },
        .action  = TB_SYMBOL_PREPARE_SOURCE,
        .support = support
    }, fact);
    tb_symbol_evidence_release(support);
    return outcome;
}


TbSymbolOutcome_e tb_symbol_browser_compile_source(TbSymbolBrowser_t *browser, size_t ordinal,
    TbSymbolPreparedFact_t *source, uint64_t line)
{
    TbSymbolPreparedView_t selection;
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || browser->shutting_down || !browser->root_ready ||
        !tb_symbol_prepared_view(source, &selection) || selection.action != TB_SYMBOL_PREPARE_SOURCE)
        return TB_SYMBOL_STALE;

    BrowserArtifact_t *artifact = find_artifact(browser, selection.capture.context);
    BrowserPane_t *pane = pane_owner(browser, ordinal);
    if (!artifact || artifact->view.state != TB_SYMBOL_BROWSER_OPEN || !artifact->planned ||
        !pane || pane->retiring)
        return TB_SYMBOL_STALE;
    if ((pane->details && pane->detail_outcome == TB_SYMBOL_PENDING) ||
        tb_symbol_prepare_results_busy(pane->preparation) || tb_symbol_native_results_busy(pane->native) ||
        tb_symbol_source_results_busy(pane->compiled))
        return TB_SYMBOL_RESOURCE_FAILURE;

    if (!pane->compiled) {
        pane->compiled = tb_symbol_source_results_create((TbSymbolResultsConfig_t) {
            .helper       = browser->helper,
            .artifacts    = browser->artifacts,
            .evidence     = browser->evidence,
            .frontend     = browser->frontend,
            .construction = &browser->construction,
            .identities   = &browser->ids,
            .consumer     = BROWSER_COMPILED_CONSUMER + ordinal
        }, browser->prepared);
        if (!pane->compiled)
            return TB_SYMBOL_RESOURCE_FAILURE;
    }
    TbSymbolDiscoveryBuild_t build = build_request(browser, artifact,
        artifact->view.primary ? TB_SYMBOL_COMPANION_ORIGIN_COMPANION : TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        selection.capture, TB_SYMBOL_SEARCH_DWARF);
    size_t bytes = tb_symbol_discovery_build_size(build);
    if (!bytes)
        return TB_SYMBOL_UNSUPPORTED;
    unsigned char *encoded = allocate(&browser->construction, bytes);
    if (!encoded)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolOutcome_e outcome = TB_SYMBOL_MALFORMED;
    if (tb_symbol_discovery_build_encode(build, encoded, bytes))
        outcome = tb_symbol_source_results_request(pane->compiled, (TbSymbolSourceResultsRequest_t) {
            .source   = source,
            .recipe   = {
                .data  = encoded,
                .bytes = bytes
            },
            .line     = line,
            .capacity = TB_SYMBOL_SOURCE_COMPILED_LIMIT
        });
    free(encoded);
    (void)tb_symbol_budget_release(&browser->construction, bytes);
    if (outcome == TB_SYMBOL_SUCCESS)
        pane->compiled_outcome = TB_SYMBOL_PENDING;
    return outcome;
}


void tb_symbol_browser_compile_cancel(TbSymbolBrowser_t *browser, size_t ordinal)
{
    if (browser && ordinal < TB_SYMBOL_BROWSER_PANES && browser->panes[ordinal])
        tb_symbol_source_results_cancel(browser->panes[ordinal]->compiled);
}


TbSymbolOutcome_e tb_symbol_browser_compile_outcome(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || !browser->panes[ordinal] ||
        !browser->panes[ordinal]->compiled)
        return TB_SYMBOL_UNSUPPORTED;
    return browser->panes[ordinal]->compiled_outcome;
}


bool tb_symbol_browser_compiled_source(const TbSymbolBrowser_t *browser, const TbSymbolPreparedView_t *source,
    uint64_t line, TbSymbolPreparedFact_t **facts, size_t capacity, size_t *count, uint64_t *proposed_line)
{
    if (!browser || browser->shutting_down)
        return false;
    for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
        BrowserPane_t *pane = browser->panes[i];
        if (pane && !pane->retiring && tb_symbol_source_results_facts(pane->compiled, source, line,
                facts, capacity, count, proposed_line))
            return true;
    }
    return false;
}


TbSymbolOutcome_e tb_symbol_browser_prepare_source(TbSymbolBrowser_t *browser,
    TbSymbolBrowserPosition_t position, TbSymbolPreparedFact_t **fact)
{
    TbSymbolDetailView_t details;
    TbSymbolDetailSource_t source;
    bool historical;
    if (!fact || !tb_symbol_browser_detail_view(browser, position.pane, &details, &historical) || historical ||
        !tb_symbol_browser_detail_source(browser, position, &source))
        return TB_SYMBOL_STALE;
    if (!source.has_line || !source.line || !source.path.data || !source.path.bytes ||
        source.path.bytes >= 4096 || memchr(source.path.data, 0, source.path.bytes))
        return TB_SYMBOL_UNSUPPORTED;

    char path[4096];
    memcpy(path, source.path.data, source.path.bytes);
    path[source.path.bytes] = '\0';
    TbSymbolEvidenceFact_t *support = tb_symbol_detail_results_support(browser->panes[position.pane]->details);
    TbSymbolOutcome_e outcome = tb_symbol_prepared_publish(browser->prepared, (TbSymbolPreparedRequest_t) {
        .location = {
            .record            = details.record,
            .source_record     = source.owner,
            .kind              = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
            .line              = source.line,
            .source_derivation = source.derivation,
            .path              = path
        },
        .action  = TB_SYMBOL_PREPARE_SOURCE,
        .support = support
    }, fact);
    tb_symbol_evidence_release(support);

    return outcome;
}


bool tb_symbol_browser_detail_view(const TbSymbolBrowser_t *browser, size_t ordinal,
                                   TbSymbolDetailView_t *view, bool *historical)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_symbol_detail_results_view(pane->details, view, historical);
}


bool tb_symbol_browser_detail_source(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                     TbSymbolDetailSource_t *source)
{
    size_t ordinal = position.pane;

    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_symbol_detail_results_source(pane->details, position.item, source);
}


bool tb_symbol_browser_detail_relation(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                       TbSymbolDetailRelation_t *relation)
{
    size_t ordinal          = position.pane;
    size_t relation_ordinal = position.item;

    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring &&
           tb_symbol_detail_results_relation(pane->details, relation_ordinal, relation);
}


bool tb_symbol_browser_detail_inline(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                     TbSymbolDetailInline_t *instance)
{
    size_t ordinal          = position.pane;
    size_t instance_ordinal = position.item;

    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring &&
           tb_symbol_detail_results_inline(pane->details, instance_ordinal, instance);
}


TbSymbolOutcome_e tb_symbol_browser_detail_outcome(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && pane->details ? pane->detail_outcome : TB_SYMBOL_UNSUPPORTED;
}


TbSymbolOutcome_e tb_symbol_browser_query_outcome(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane ? pane->outcome : TB_SYMBOL_UNSUPPORTED;
}


static TbSymbolOutcome_e browser_source_request(TbSymbolBrowser_t *browser, size_t destination,
                                                 TbSourcePreviewRequest_t request)
{
    if (!browser || destination >= TB_SYMBOL_BROWSER_PANES || browser->shutting_down || !browser->root_ready)
        return TB_SYMBOL_STALE;

    BrowserPane_t *pane = pane_owner(browser, destination);
    if (!pane)
        return TB_SYMBOL_RESOURCE_FAILURE;
    if (!pane->source) {
        pane->source = tb_source_preview_create((TbSourcePreviewConfig_t) {
            .helper       = browser->helper,
            .artifacts    = browser->artifacts,
            .frontend     = browser->frontend,
            .construction = &browser->construction,
            .identities   = &browser->ids,
            .consumer     = BROWSER_SOURCE_CONSUMER + destination,
            .root         = browser->root,
            .root_key     = browser->root_key,
            .file_bytes   = browser->file_bytes,
        });
        if (!pane->source)
            return TB_SYMBOL_RESOURCE_FAILURE;
    }
    TbSymbolOutcome_e outcome = tb_source_preview_request(pane->source, request);
    if (outcome == TB_SYMBOL_SUCCESS)
        pane->source_outcome = TB_SYMBOL_PENDING;
    return outcome;
}


TbSymbolOutcome_e tb_symbol_browser_source_prepared(TbSymbolBrowser_t *browser,
    TbSymbolPreparedFact_t *fact, const char *local_path, size_t destination)
{
    TbSymbolPreparedView_t view;
    if (!tb_symbol_prepared_view(fact, &view) || view.action != TB_SYMBOL_PREPARE_SOURCE ||
        !view.location.path)
        return TB_SYMBOL_STALE;

    TbSymbolEvidenceFact_t *support = tb_symbol_prepared_support(fact);
    if (!support)
        return TB_SYMBOL_STALE;

    TbSymbolOutcome_e outcome = browser_source_request(browser, destination, (TbSourcePreviewRequest_t) {
        .artifact = view.capture,
        .record   = view.location.record,
        .source   = {
            .owner      = view.location.source_record,
            .path       = {
                .data  = (const unsigned char *)view.location.path,
                .bytes = strlen(view.location.path)
            },
            .line       = view.location.line,
            .status     = TB_SYMBOL_PROVENANCE_READY,
            .derivation = view.location.source_derivation,
            .has_line   = true
        },
        .support    = support,
        .local_path = local_path && *local_path ? local_path : view.location.path
    });
    tb_symbol_evidence_release(support);
    return outcome;
}


TbSymbolOutcome_e tb_symbol_browser_source(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                           const char *local_path, size_t destination)
{
    size_t ordinal = position.pane;

    if (!browser || ordinal >= TB_SYMBOL_BROWSER_PANES || destination >= TB_SYMBOL_BROWSER_PANES ||
        browser->shutting_down || !browser->root_ready)
        return TB_SYMBOL_MALFORMED;

    TbSymbolDetailView_t   detail;
    TbSymbolDetailSource_t source;
    bool                   historical;
    if (!tb_symbol_browser_detail_view(browser, ordinal, &detail, &historical) || historical ||
        !tb_symbol_browser_detail_source(browser, position, &source))
        return TB_SYMBOL_STALE;

    char recorded[TB_SYMBOL_COMPANION_PATH_BYTES];
    if (!local_path) {
        if (source.path.bytes >= sizeof(recorded) || memchr(source.path.data, 0, source.path.bytes))
            return TB_SYMBOL_UNSUPPORTED;
        memcpy(recorded, source.path.data, source.path.bytes);
        recorded[source.path.bytes] = 0;
        local_path                  = recorded;
    }
    TbSymbolEvidenceFact_t *support = tb_symbol_detail_results_support(browser->panes[ordinal]->details);
    if (!support)
        return TB_SYMBOL_STALE;
    TbSymbolOutcome_e outcome = browser_source_request(browser, destination, (TbSourcePreviewRequest_t) {
                                                                            .artifact   = detail.capture,
                                                                            .record     = detail.record,
                                                                            .source     = source,
                                                                            .support    = support,
                                                                            .local_path = local_path,
                                                                        });
    tb_symbol_evidence_release(support);
    return outcome;
}


bool tb_symbol_browser_source_view(const TbSymbolBrowser_t *browser, size_t ordinal,
                                   TbSourcePreviewView_t *view)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_source_preview_view(pane->source, view);
}


bool tb_symbol_browser_source_line(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                   TbSymbolMatchText_t *line)
{
    size_t ordinal      = position.pane;
    size_t line_ordinal = position.item;

    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && !pane->retiring && tb_source_preview_line(pane->source, line_ordinal, line);
}


bool tb_symbol_browser_source_text(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                   TbSymbolMatchText_t *line)
{
    BrowserPane_t *pane =
        browser && position.pane < TB_SYMBOL_BROWSER_PANES ? browser->panes[position.pane] : NULL;

    return pane && !pane->retiring && tb_source_preview_text(pane->source, position.item, line);
}


bool tb_symbol_browser_source_busy(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && tb_source_preview_busy(pane->source);
}


TbSymbolOutcome_e tb_symbol_browser_source_outcome(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && pane->source ? pane->source_outcome : TB_SYMBOL_UNSUPPORTED;
}


const char *tb_symbol_browser_source_error(const TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return tb_source_preview_error(pane ? pane->source : NULL);
}


void tb_symbol_browser_source_cancel(TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;
    if (pane)
        tb_source_preview_cancel(pane->source);
}


bool tb_symbol_browser_source_cleanup(TbSymbolBrowser_t *browser, size_t ordinal)
{
    BrowserPane_t *pane = browser && ordinal < TB_SYMBOL_BROWSER_PANES ? browser->panes[ordinal] : NULL;

    return pane && tb_source_preview_retry_cleanup(pane->source);
}


void tb_symbol_browser_shutdown(TbSymbolBrowser_t *browser)
{
    if (!browser || browser->shutting_down)
        return;

    browser->shutting_down = true;
    tb_symbol_browser_cancel_open(browser);
    tb_symbol_browser_cancel_companion(browser);
    for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
        BrowserPane_t *pane = browser->panes[i];
        if (pane) {
            cancel_scope(pane->pending);
            cancel_scope(pane->retired);
            (void)tb_symbol_results_close(pane->results);
            tb_symbol_detail_results_cancel(pane->details);
            tb_symbol_prepare_results_cancel(pane->preparation);
            tb_symbol_native_results_cancel(pane->native);
            tb_symbol_source_results_cancel(pane->compiled);
            tb_source_preview_shutdown(pane->source);
        }
    }
    for (BrowserArtifact_t *artifact = browser->first; artifact; artifact = artifact->next) {
        if (artifact->view.context && !artifact->cleaning)
            (void)tb_symbol_browser_close(browser, artifact->view.context);
    }
}


bool tb_symbol_browser_pending(const TbSymbolBrowser_t *browser)
{
    if (!browser)
        return false;
    if (browser->active || browser->job.outstanding || browser->load || browser->discovering)
        return true;
    for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
        BrowserPane_t *pane = browser->panes[i];
        if (pane && (pane->retiring || pane->pending || pane->retired || pane->result_pending ||
                     (pane->details && pane->detail_outcome == TB_SYMBOL_PENDING) ||
                     tb_symbol_prepare_results_busy(pane->preparation) ||
                     tb_symbol_native_results_busy(pane->native) ||
                     tb_symbol_source_results_busy(pane->compiled) ||
                     tb_source_preview_busy(pane->source)))
            return true;
    }

    return false;
}


TbSymbolOutcome_e tb_symbol_browser_step(TbSymbolBrowser_t *browser)
{
    if (!browser)
        return TB_SYMBOL_MALFORMED;

    size_t ordinal = browser->pane_cursor++ % TB_SYMBOL_BROWSER_PANES;
    for (size_t i = 1; i < TB_SYMBOL_BROWSER_PANES && !browser->panes[ordinal]; ++i)
        ordinal = browser->pane_cursor++ % TB_SYMBOL_BROWSER_PANES;
    BrowserPane_t *pane = browser->panes[ordinal];
    if (pane) {
        pane_step(browser, pane);
        if ((browser->shutting_down || pane->retiring) && !pane->pending && !pane->retired) {
            if (pane->results && tb_symbol_results_destroy(pane->results))
                pane->results = NULL;
            if (pane->details && tb_symbol_detail_results_destroy(pane->details))
                pane->details = NULL;
            if (pane->preparation && tb_symbol_prepare_results_destroy(pane->preparation))
                pane->preparation = NULL;
            if (pane->native && tb_symbol_native_results_destroy(pane->native))
                pane->native = NULL;
            if (pane->compiled && tb_symbol_source_results_destroy(pane->compiled))
                pane->compiled = NULL;
            if (pane->source && tb_source_preview_destroy(pane->source))
                pane->source = NULL;
            if (!pane->results && !pane->details && !pane->preparation && !pane->native &&
                !pane->compiled && !pane->source) {
                free(pane);
                browser->panes[ordinal] = NULL;
                (void)tb_symbol_budget_release(browser->frontend, sizeof(*pane));
            }
        }
    }
    (void)tb_symbol_evidence_collect(browser->evidence);
    TbSymbolCompanionRetired_t retired;
    bool                       found = false;
    if (tb_symbol_companion_collect(browser->companions, &retired, &found) == TB_SYMBOL_SUCCESS && found) {
        BrowserArtifact_t *child = find_artifact(browser, retired.context);
        if (child && child->content == retired.content) {
            /* Invalid supporting relationships withdraw dependent displays;
             * collection never upgrades them to trustworthy history. */
            for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
                BrowserPane_t *dependent = browser->panes[i];
                if (!dependent)
                    continue;
                tb_symbol_detail_results_withdraw(dependent->details, retired.context);
                tb_symbol_prepare_results_withdraw(dependent->preparation, retired.context);
                tb_symbol_native_results_close(dependent->native, retired.context);
                tb_symbol_source_results_close(dependent->compiled, retired.context);
                tb_source_preview_withdraw(dependent->source, retired.context);
            }
            tb_symbol_native_profiles_close(browser->native_profiles, retired.context);
            child->cleaning   = true;
            child->view.state = TB_SYMBOL_BROWSER_CLOSING;
        }
    }


    BrowserJob_t      *job      = &browser->job;
    BrowserArtifact_t *artifact = browser->active;
    if (job->outstanding) {
        if (browser->load_job && job->operation != TB_SYMBOL_OPERATION_CATALOG_PLAN) {
            TbSymbolAcquireOffer_t offer;
            if (job->operation == TB_SYMBOL_OPERATION_ACQUIRE && !browser->load_offered &&
                tb_symbol_helper_offer(browser->helper, job->identity, &offer)) {
                browser->load_offered = true;
                if (tb_symbol_companion_load_offer(browser->load, job->identity, job->process, offer) ==
                        TB_SYMBOL_SUCCESS &&
                    !tb_symbol_helper_grant(browser->helper, job->identity, offer.bytes))
                    (void)tb_symbol_companion_load_cancel(browser->load);
            }
            TbSymbolCompanionLoadInfo_t info = tb_symbol_companion_load_info(browser->load);
            if (info.cancel_required && !job->cancel_sent) {
                (void)tb_symbol_helper_cancel(browser->helper, job->identity);
                job->cancel_sent = true;
            }
        }
        if (!browser->load_job && job->operation == TB_SYMBOL_OPERATION_ACQUIRE && artifact &&
            !artifact->offered) {
            TbSymbolAcquireOffer_t offer;
            if (tb_symbol_helper_offer(browser->helper, job->identity, &offer)) {
                record_offer(browser, artifact, offer);
                if (!artifact->cleaning &&
                    !tb_symbol_helper_grant(browser->helper, job->identity, offer.bytes))
                    cleanup_begin(browser, TB_SYMBOL_OPERATIONAL_FAILURE, artifact, 0);
            }
        }
        if (!browser->load_job && artifact && artifact->cleaning && !job->cancel_sent &&
            job->operation != TB_SYMBOL_OPERATION_REMOVE_FILE &&
            job->operation != TB_SYMBOL_OPERATION_DISCARD_EMPTY &&
            job->operation != TB_SYMBOL_OPERATION_CREATE_STORAGE) {
            (void)tb_symbol_helper_cancel(browser->helper, job->identity);
            job->cancel_sent = true;
        }
        if (job->complete && job->released)
            finish_job(browser);
        return TB_SYMBOL_PENDING;
    }
    if (!browser->active && !browser->load && !browser->discovering) {
        for (BrowserArtifact_t *candidate = browser->first; candidate; candidate = candidate->next) {
            if (candidate->view.state == TB_SYMBOL_BROWSER_CLOSING) {
                browser->active = candidate;
                break;
            }
        }
    }
    TbSymbolHelperState_e state = tb_symbol_helper_state(browser->helper);
    if (state != TB_SYMBOL_HELPER_READY) {
        if (browser->active && (state == TB_SYMBOL_HELPER_UNAVAILABLE || state == TB_SYMBOL_HELPER_IDLE)) {
            browser->active->view.state = TB_SYMBOL_BROWSER_BLOCKED;
            browser->active->cleaning   = true;
            browser->active             = NULL;
            message(
                browser,
                "Helper unavailable; interrupted work failed. Restart and cleanup require explicit actions.");
        }
        return browser->active ? TB_SYMBOL_PENDING : TB_SYMBOL_SUCCESS;
    }
    if (browser->load || browser->discovering) {
        companion_step(browser);
        return browser->companion_outcome;
    }
    if (browser->active)
        return manage_artifact(browser);
    bool panes_retired = true;
    for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
        if (browser->panes[i])
            panes_retired = false;
    }
    if (browser->shutting_down && panes_retired && !browser->first && browser->root_ready &&
        !browser->root_blocked) {
        uint64_t words[] = {browser->root_key.device, browser->root_key.inode};
        return submit(browser, TB_SYMBOL_OPERATION_REMOVE_STORAGE, words, 2, browser->root, NULL);
    }

    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_browser_destroy(TbSymbolBrowser_t *browser)
{
    if (!browser)
        return true;
    if (browser->first || browser->job.outstanding || browser->root_ready || browser->root_blocked ||
        browser->inspection || browser->lease || browser->load || browser->candidate ||
        browser->discovery_fact) {
        return false;
    }
    for (size_t i = 0; i < TB_SYMBOL_BROWSER_PANES; ++i) {
        if (browser->panes[i])
            return false;
    }
    tb_symbol_native_profiles_destroy(browser->native_profiles);
    browser->native_profiles = NULL;
    if (!tb_symbol_runtime_images_destroy(browser->runtime_images))
        return false;
    browser->runtime_images = NULL;
    if (!tb_symbol_prepared_destroy(browser->prepared))
        return false;
    browser->prepared = NULL;
    if (!tb_symbol_query_scopes_destroy(browser->scopes))
        return false;
    browser->scopes = NULL;
    if (!tb_symbol_companions_destroy(browser->companions))
        return false;
    browser->companions = NULL;
    if (!tb_symbol_evidence_destroy(browser->evidence))
        return false;

    TbSymbolBudget_t *frontend = browser->frontend;
    free(browser);
    (void)tb_symbol_budget_release(frontend, sizeof(*browser));

    return true;
}
