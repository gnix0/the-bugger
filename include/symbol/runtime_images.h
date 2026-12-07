#ifndef THE_BUGGER_SYMBOL_RUNTIME_IMAGES_H
#define THE_BUGGER_SYMBOL_RUNTIME_IMAGES_H

#include "symbol/runtime.h"

enum {
    TB_SYMBOL_RUNTIME_IMAGES   = 64,
    TB_SYMBOL_RUNTIME_SECTIONS = 256
};

typedef struct {
    TbSymbolArtifactCapture_t       capture;
    TbSymbolRuntimeContext_t        context;
    TbSymbolMappingProfile_e        profile;
    uint64_t                        correspondence;
    uint64_t                        instance_evidence;
    uint64_t                        mapping_evidence;
    size_t                          matching_instances;
    const TbSymbolRuntimeBinding_t *sections;
    size_t                          section_count;
} TbSymbolRuntimeImageRequest_t;

typedef struct {
    uint64_t receipt;
    uint64_t section;
} TbSymbolRuntimeSelection_t;

/* Metadata proof ownership for qualified adapter producers, not an ELF decoder
 * or a replacement for the existing debugger image-navigation model. No file,
 * PID, procfs mapping, build ID, path or legacy trust flag is promoted here.
 * The adapter must independently establish the supplied correspondence, complete
 * instance multiplicity and section mappings before admission. There is no
 * automatic or default qualified producer. Reviewed and backend provenance stay
 * distinct. Neither produces access authorization.
 * Constructor ceilings are 64 instances and 256 strictly section-ordered mappings
 * per instance, without overlapping artifact/runtime extents. Positive capacities
 * and all copied mappings/bookkeeping count in
 * the prepared-fact account, itself a descendant of frontend and <=8 MiB. */
TbSymbolRuntimeImages_t *tb_symbol_runtime_images_create(TbSymbolBudget_t *frontend,
                                                         TbSymbolBudget_t *prepared, size_t images,
                                                         size_t sections, uint64_t *identities);
/* Destruction refuses outstanding dispatch borrowers; no proof owner is freed
 * behind a queued guard. Retain requires the same prepared account. */
bool tb_symbol_runtime_images_retain(TbSymbolRuntimeImages_t *owner, TbSymbolBudget_t *prepared);
void tb_symbol_runtime_images_release(TbSymbolRuntimeImages_t *owner);
bool tb_symbol_runtime_images_destroy(TbSymbolRuntimeImages_t *owner);
/* Copies/reserves a complete immutable candidate before replacing this exact
 * context's prior instance. Returns a nonreused selected identity. A reported
 * repeated load withdraws existing bindings for that content and is UNSUPPORTED.
 * Resource/shape failure cannot silently change unrelated established bindings. */
TbSymbolOutcome_e tb_symbol_runtime_image_publish(TbSymbolRuntimeImages_t      *owner,
                                                  TbSymbolRuntimeImageRequest_t request, uint64_t *identity);
/* Establish a fresh binding to the same exact selected instance for the current
 * stop/context. Independent mapping/target/session/process stamps must still
 * agree; these queries perform no revalidation I/O or debugger access. Adapter
 * proof revocation calls withdraw before any further dispatch is possible. */
TbSymbolOutcome_e tb_symbol_runtime_image_binding(const TbSymbolRuntimeImages_t *owner,
    TbSymbolRuntimeSelection_t selection, TbSymbolRuntimeContext_t current,
    TbSymbolRuntimeBinding_t *binding);
bool tb_symbol_runtime_image_current(const TbSymbolRuntimeImages_t  *owner,
                                     const TbSymbolRuntimeBinding_t *binding,
                                     TbSymbolRuntimeContext_t        current);
/* Persistent installation identity only, including while running. Ignores the
 * stopped flag and stop/frame selection; still requires the exact receipt,
 * process, target, instance and mapping epoch. Never use this in place of
 * current stopped resolution or an access/dispatch authorization check. */
bool tb_symbol_runtime_image_instance_current(const TbSymbolRuntimeImages_t *owner,
    const TbSymbolRuntimeBinding_t *binding, TbSymbolRuntimeContext_t current);
void tb_symbol_runtime_image_withdraw(TbSymbolRuntimeImages_t *owner, uint64_t identity);
void tb_symbol_runtime_images_close(TbSymbolRuntimeImages_t *owner, uint64_t context);
/* Session loss, loader uncertainty or failed proof reconciliation revokes all
 * bindings. Offline prepared facts are independently owned and unaffected. */
void tb_symbol_runtime_images_clear(TbSymbolRuntimeImages_t *owner);

#endif // THE_BUGGER_SYMBOL_RUNTIME_IMAGES_H
