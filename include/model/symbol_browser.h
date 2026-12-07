#ifndef THE_BUGGER_MODEL_SYMBOL_BROWSER_H
#define THE_BUGGER_MODEL_SYMBOL_BROWSER_H

#include "model/source_preview.h"
#include "symbol/catalog_plan.h"
#include "symbol/detail_results.h"
#include "symbol/prepare_results.h"
#include "symbol/runtime_images.h"
#include "symbol/native_results.h"
#include "symbol/source_results.h"
#include "symbol/policy.h"

typedef struct tb_symbol_browser TbSymbolBrowser_t;

enum { TB_SYMBOL_BROWSER_PANES = 32, TB_SYMBOL_BROWSER_TEXT = 1024 };

typedef enum {
    TB_SYMBOL_BROWSER_OPENING,
    TB_SYMBOL_BROWSER_OPEN,
    TB_SYMBOL_BROWSER_CLOSING,
    TB_SYMBOL_BROWSER_BLOCKED,
    TB_SYMBOL_BROWSER_UNAVAILABLE
} TbSymbolBrowserState_e;

typedef struct {
    uint64_t               context;
    uint64_t               primary;
    uint64_t               bytes;
    const char            *origin;
    TbSymbolBrowserState_e state;
    TbSymbolOutcome_e      outcome;
    unsigned               limitations;
    int                    system_error;
} TbSymbolBrowserArtifact_t;

typedef struct {
    uint64_t                  selected;
    TbSymbolCompanionOrigin_e origin;
    TbSymbolDiscoveryWindow_t filters;
} TbSymbolBrowserSearch_t;

/* A pane ordinal and its selected member/row are separate coordinates. */
typedef struct {
    size_t pane;
    size_t item;
} TbSymbolBrowserPosition_t;

/* Shared offline frontend coordinator. Borrow helper, artifact registry and
 * aggregate through destruction. Construction is inert: no filesystem access,
 * process start, discovery or debugger calls. The caller pumps the helper using
 * the callbacks below and services step independently of debugger progress.
 * Artifact/request identities remain distinct; the helper's request domain is
 * exclusively allocated here and passed to its per-pane results owners. */
TbSymbolBrowser_t *tb_symbol_browser_create(TbSymbolHelper_t *helper, TbSymbolArtifacts_t *artifacts,
                                            TbSymbolBudget_t *frontend, uint64_t file_bytes);
/* Explicit Open; absolute complete path, bounded by the existing source-path
 * consumer. Starts an idle helper, never silently restarts a failed one.
 * One artifact-management transaction at a time; saturation reports Busy.
 * Frozen-byte admission is independent of runtime correspondence/authority. */
TbSymbolAdmission_e tb_symbol_browser_open(TbSymbolBrowser_t *browser, const char *path);
bool tb_symbol_browser_close(TbSymbolBrowser_t *browser, uint64_t context);
void tb_symbol_browser_cancel_open(TbSymbolBrowser_t *browser);
/* Explicit bounded local GNU discovery/attachment, never initiated by Search.
 * Discovery tries documented debuglink/build-ID locations and an optional
 * configured root after /usr/lib/debug. No network or recursive search. */
TbSymbolOutcome_e tb_symbol_browser_attach(TbSymbolBrowser_t *browser, uint64_t primary, const char *path,
                                           TbSymbolCompanionMatch_e method);
TbSymbolOutcome_e tb_symbol_browser_discover(TbSymbolBrowser_t *browser, uint64_t primary, const char *root);
TbSymbolOutcome_e tb_symbol_browser_detach(TbSymbolBrowser_t *browser, uint64_t primary);
void tb_symbol_browser_cancel_companion(TbSymbolBrowser_t *browser);
bool tb_symbol_browser_companion_retry(TbSymbolBrowser_t *browser);
TbSymbolOutcome_e tb_symbol_browser_companion_outcome(const TbSymbolBrowser_t *browser);

/* Explicit recovery only. Existing valid snapshots/backing survive worker loss.
 * Does not rescan, repeat a search, or retry failed cleanup. */
bool tb_symbol_browser_restart(TbSymbolBrowser_t *browser);
bool tb_symbol_browser_retry_cleanup(TbSymbolBrowser_t *browser, uint64_t context);
size_t tb_symbol_browser_count(const TbSymbolBrowser_t *browser);
bool tb_symbol_browser_artifact(const TbSymbolBrowser_t *browser, size_t ordinal,
                                TbSymbolBrowserArtifact_t *view);
const char *tb_symbol_browser_storage(const TbSymbolBrowser_t *browser);
const char *tb_symbol_browser_status(const TbSymbolBrowser_t *browser);
bool tb_symbol_browser_pending(const TbSymbolBrowser_t *browser);
TbSymbolOutcome_e tb_symbol_browser_step(TbSymbolBrowser_t *browser);
bool tb_symbol_browser_receive(void *context, const TbSymbolWorkIdentity_t *identity,
                               TbSymbolHelperResult_t result);
bool tb_symbol_browser_released(void *context, const TbSymbolWorkIdentity_t *identity,
                                uint64_t process_generation);

/* Explicit per-pane Search. Copies draft text before returning; later editing
 * cannot alter this commitment. Filters run before the fixed window ceiling.
 * selected=0 captures All Open at commitment. No implicit companion discovery.
 * Query IDs are assigned here; caller identity/handle/begin fields are ignored. */
TbSymbolOutcome_e tb_symbol_browser_search(TbSymbolBrowser_t *browser, size_t pane,
                                           TbSymbolBrowserSearch_t request);
TbSymbolOutcome_e tb_symbol_browser_navigate(TbSymbolBrowser_t *browser, size_t pane, uint64_t begin,
                                             bool reconstruct);
void tb_symbol_browser_cancel(TbSymbolBrowser_t *browser, size_t pane);
/* A removed layout pane retires independently before its ordinal can be reused. */
void tb_symbol_browser_retire_pane(TbSymbolBrowser_t *browser, size_t pane);
bool tb_symbol_browser_coverage(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                TbSymbolDiscoveryReceipt_t *receipt);
bool tb_symbol_browser_view(const TbSymbolBrowser_t *browser, size_t pane, TbSymbolMergedView_t *view,
                            bool *historical);
bool tb_symbol_browser_row(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                           size_t *member, TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row);
TbSymbolOutcome_e tb_symbol_browser_details(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position);
bool tb_symbol_browser_detail_view(const TbSymbolBrowser_t *browser, size_t pane, TbSymbolDetailView_t *view,
                                   bool *historical);
bool tb_symbol_browser_detail_source(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                     TbSymbolDetailSource_t *source);
bool tb_symbol_browser_detail_relation(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                       TbSymbolDetailRelation_t *relation);
bool tb_symbol_browser_detail_inline(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                     TbSymbolDetailInline_t *instance);
TbSymbolOutcome_e tb_symbol_browser_detail_outcome(const TbSymbolBrowser_t *browser, size_t pane);
TbSymbolOutcome_e tb_symbol_browser_query_outcome(const TbSymbolBrowser_t *browser, size_t pane);

/* Explicit inert action preparation for the exact selected row. Shares the
 * pane's detail/preparation slot; Busy preserves prior facts. Source uses an
 * explicitly selected full source derivation from current details instead.
 * Returned handles are independently retained; callers release them. */
/* Qualified adapters alone populate this proof owner. It starts empty and
 * does not promote the existing debugger image-navigation trust model. */
TbSymbolRuntimeImages_t *tb_symbol_browser_runtime_images(TbSymbolBrowser_t *browser);
/* Register one frontend-owned native context provider, without starting work or
 * granting eligibility. Bind is a separate explicit metadata-only operation. */
bool tb_symbol_browser_native_context(TbSymbolBrowser_t *browser, tb_symbol_native_context_fn current,
    void *user);
TbSymbolNativeProfiles_t *tb_symbol_browser_native_profiles(TbSymbolBrowser_t *browser);
TbSymbolOutcome_e tb_symbol_browser_bind_native(TbSymbolBrowser_t *browser, size_t pane,
    TbSymbolPreparedFact_t *fact);
TbSymbolOutcome_e tb_symbol_browser_bind_outcome(const TbSymbolBrowser_t *browser, size_t pane);
TbSymbolOutcome_e tb_symbol_browser_prepare(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
    TbSymbolPrepareAction_e action);
TbSymbolPreparedFact_t *tb_symbol_browser_prepared(const TbSymbolBrowser_t *browser, size_t pane);
TbSymbolOutcome_e tb_symbol_browser_prepare_outcome(const TbSymbolBrowser_t *browser, size_t pane);
/* Explicit helper preparation; the callback getter only borrows a complete
 * accepted set and never starts work or resolves a live address. */
TbSymbolOutcome_e tb_symbol_browser_compile_source(TbSymbolBrowser_t *browser, size_t pane,
    TbSymbolPreparedFact_t *source, uint64_t line);
void tb_symbol_browser_compile_cancel(TbSymbolBrowser_t *browser, size_t pane);
TbSymbolOutcome_e tb_symbol_browser_compile_outcome(const TbSymbolBrowser_t *browser, size_t pane);
bool tb_symbol_browser_compiled_source(const TbSymbolBrowser_t *browser, const TbSymbolPreparedView_t *source,
    uint64_t line, TbSymbolPreparedFact_t **facts, size_t capacity, size_t *count, uint64_t *proposed_line);

TbSymbolOutcome_e tb_symbol_browser_prepare_source(TbSymbolBrowser_t *browser,
    TbSymbolBrowserPosition_t position, TbSymbolPreparedFact_t **fact);

/* Exact current Source snapshot selection; never substitutes the latest detail row. */
TbSymbolOutcome_e tb_symbol_browser_prepare_preview(TbSymbolBrowser_t *browser, size_t pane,
    uint64_t snapshot, TbSymbolPreparedFact_t **fact);

/* Explicit native Source browsing into an independently owned destination.
 * A NULL local_path uses the exact recorded absolute path; a supplied complete
 * path is a reviewed local mapping. No debugger Source selection or live action. */
TbSymbolOutcome_e tb_symbol_browser_source(TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                           const char *local_path, size_t destination);
/* Explicit recorded-file browsing after saved intent was reassociated to fresh
 * Source facts. Retains unverified source correspondence; no GDB operation. */
TbSymbolOutcome_e tb_symbol_browser_source_prepared(TbSymbolBrowser_t *browser,
    TbSymbolPreparedFact_t *fact, const char *local_path, size_t destination);
bool tb_symbol_browser_source_view(const TbSymbolBrowser_t *browser, size_t pane,
                                   TbSourcePreviewView_t *view);
bool tb_symbol_browser_source_line(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                   TbSymbolMatchText_t *line);
bool tb_symbol_browser_source_text(const TbSymbolBrowser_t *browser, TbSymbolBrowserPosition_t position,
                                   TbSymbolMatchText_t *line);
bool tb_symbol_browser_source_busy(const TbSymbolBrowser_t *browser, size_t pane);
TbSymbolOutcome_e tb_symbol_browser_source_outcome(const TbSymbolBrowser_t *browser, size_t pane);
const char *tb_symbol_browser_source_error(const TbSymbolBrowser_t *browser, size_t pane);
void tb_symbol_browser_source_cancel(TbSymbolBrowser_t *browser, size_t pane);
bool tb_symbol_browser_source_cleanup(TbSymbolBrowser_t *browser, size_t pane);

/* Begin orderly asynchronous closure while helper service remains available.
 * Releases one owner per step, with exact supervised cleanup confirmation.
 * Failure retains charges and diagnostic path; destruction refuses outstanding
 * files/jobs/evidence. It never asserts cleanup from EOF or process death. */
void tb_symbol_browser_shutdown(TbSymbolBrowser_t *browser);
bool tb_symbol_browser_destroy(TbSymbolBrowser_t *browser);

#endif // THE_BUGGER_MODEL_SYMBOL_BROWSER_H
