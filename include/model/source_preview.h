#ifndef THE_BUGGER_MODEL_SOURCE_PREVIEW_H
#define THE_BUGGER_MODEL_SOURCE_PREVIEW_H

#include "symbol/detail_results.h"
#include "symbol/source_check.h"

typedef struct tb_source_preview TbSourcePreview_t;

typedef struct {
    TbSymbolHelper_t    *helper;
    TbSymbolArtifacts_t *artifacts;
    TbSymbolBudget_t    *frontend;
    TbSymbolBudget_t    *construction;
    TbSymbolResultIds_t *identities;
    uint64_t             consumer;
    const char          *root;
    TbSymbolStorageKey_t root_key;
    uint64_t             file_bytes;
} TbSourcePreviewConfig_t;

typedef struct {
    TbSymbolArtifactCapture_t artifact;
    TbSymbolRecordId_t        record;
    TbSymbolDetailSource_t    source;
    TbSymbolEvidenceFact_t   *support;
    const char               *local_path;
} TbSourcePreviewRequest_t;

typedef struct {
    TbSymbolArtifactCapture_t   artifact;
    TbSymbolRecordId_t          record;
    TbSymbolDetailSource_t      source;
    const char                 *local_path;
    TbSymbolSourceBytes_t       raw;
    size_t                      lines;
    size_t                      columns;
    uint64_t                    selected_line;
    TbSymbolSourceCheckStatus_e correspondence;
    bool                        line_limit;
    bool                        historical;
} TbSourcePreviewView_t;

/* Pane-local recorded Source consumer. No curses/GDB calls. Uses the existing
 * Source byte/line/path limits and the shared artifact admission accounts.
 * Root namespace remains owned by the enclosing browser until destruction.
 * Requests are explicit and retain exact native file derivation and selected
 * identity; paths never supply symbol/runtime identity or access permission. */
TbSourcePreview_t *tb_source_preview_create(TbSourcePreviewConfig_t config);
TbSymbolOutcome_e tb_source_preview_request(TbSourcePreview_t *owner, TbSourcePreviewRequest_t request);
TbSymbolOutcome_e tb_source_preview_step(TbSourcePreview_t *owner);
bool tb_source_preview_receive(TbSourcePreview_t *owner, const TbSymbolWorkIdentity_t *identity,
                               TbSymbolHelperResult_t result);
bool tb_source_preview_released(TbSourcePreview_t *owner, const TbSymbolWorkIdentity_t *identity,
                                uint64_t process_generation);
bool tb_source_preview_view(const TbSourcePreview_t *owner, TbSourcePreviewView_t *view);
/* Retained metadata support for this exact current published snapshot. */
TbSymbolEvidenceFact_t *tb_source_preview_support(const TbSourcePreview_t *owner, uint64_t snapshot);
/* Exact raw line span without its newline; callers escape for display. */
bool tb_source_preview_line(const TbSourcePreview_t *owner, size_t ordinal, TbSymbolMatchText_t *line);
/* Escaped display bytes with per-line termination; same captured raw snapshot. */
bool tb_source_preview_text(const TbSourcePreview_t *owner, size_t ordinal, TbSymbolMatchText_t *line);
void tb_source_preview_cancel(TbSourcePreview_t *owner);
void tb_source_preview_close(TbSourcePreview_t *owner, uint64_t context);
void tb_source_preview_withdraw(TbSourcePreview_t *owner, uint64_t context);
bool tb_source_preview_retry_cleanup(TbSourcePreview_t *owner);
bool tb_source_preview_busy(const TbSourcePreview_t *owner);
const char *tb_source_preview_error(const TbSourcePreview_t *owner);
/* Shutdown cancels work and retires source backing; published raw bytes remain
 * independently owned until destroy. Cleanup failure stays charged and requires
 * explicit recovery. No retry/restart, coherence upgrade or implicit reopen. */
void tb_source_preview_shutdown(TbSourcePreview_t *owner);
bool tb_source_preview_destroy(TbSourcePreview_t *owner);

#endif // THE_BUGGER_MODEL_SOURCE_PREVIEW_H
