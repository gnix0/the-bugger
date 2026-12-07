#ifndef THE_BUGGER_SYMBOL_RUNTIME_H
#define THE_BUGGER_SYMBOL_RUNTIME_H

#include "gdb/controller.h"
#include "symbol/prepared.h"

typedef enum { TB_SYMBOL_MAPPING_REVIEWED, TB_SYMBOL_MAPPING_BACKEND } TbSymbolMappingProfile_e;

/* Current selected process/instance evidence, supplied by a qualified adapter.
 * Revisions revoke previously prepared dispatches; no PID, path, load bias,
 * build ID or selected debugger image alone establishes correspondence. */
typedef struct {
    TbGdbGeneration_t generation;
    uint64_t          process;
    uint64_t          instance;
    uint64_t          instance_revision;
    uint64_t          mappings_revision;
    uint64_t          target_revision;
    bool              stopped;
} TbSymbolRuntimeContext_t;

/* One exact selected section mapping, not an image-wide relocation delta.
 * Correspondence and current-instance evidence are independent positive handles
 * from the adapter's retained, revocable proof owners. Reviewed mapping evidence
 * is distinct from backend verification and cannot supply either other claim.
 * Ambiguous repeated loads cannot produce a selected instance proof. The adapter
 * must qualify its profile before constructing this internal view; this shape
 * check does not itself establish the supplied external evidence. */
typedef struct {
    TbSymbolArtifactCapture_t capture;
    TbSymbolRuntimeContext_t  context;
    TbSymbolMappingProfile_e  profile;
    uint64_t                  receipt;
    uint64_t                  correspondence;
    uint64_t                  instance_evidence;
    uint64_t                  mapping_evidence;
    uint64_t                  section;
    uint64_t                  artifact_begin;
    uint64_t                  runtime_begin;
    uint64_t                  bytes;
    unsigned                  address_bytes;
} TbSymbolRuntimeBinding_t;

typedef struct {
    TbSymbolPreparedView_t   prepared;
    TbSymbolRuntimeBinding_t binding;
    uint64_t                 address;
    uint64_t                 bytes;
} TbSymbolRuntimeLocation_t;

/* No I/O or authority. Requires the complete requested footprint in a single
 * selected mapping and current exact fact/context/evidence; zero bytes is a
 * selected point for code navigation only. Does not infer an object size. */
TbSymbolOutcome_e tb_symbol_runtime_resolve(const TbSymbolPreparedFact_t *fact,
                                            TbSymbolRuntimeBinding_t      binding,
                                            TbSymbolRuntimeContext_t current, uint64_t bytes,
                                            TbSymbolRuntimeLocation_t *location);

/* A consumer's qualified adapter revalidates independently owned correspondence,
 * instance and mapping evidence against its current session/image inventory.
 * Returning a context is metadata-only and grants no operation authority. */
typedef bool (*tb_symbol_runtime_context_fn)(void *context, const TbSymbolRuntimeBinding_t *binding,
                                             TbSymbolRuntimeContext_t *current);
/* Called with the exact complete range and action, at admission AND final command
 * transmission. Must enforce that consumer's explicit authorization, supported
 * representation, mutation interlocks and uncertainty state. No implicit consent.
 * Callbacks must not reenter/mutate the controller or issue debugger requests. */
typedef bool (*tb_symbol_runtime_authorize_fn)(void *context, const TbSymbolRuntimeLocation_t *location);

typedef struct tb_symbol_runtime_images TbSymbolRuntimeImages_t;
typedef struct tb_symbol_runtime_guard TbSymbolRuntimeGuard_t;

/* Owned within the same prepared-fact budget. Pins immutable facts, never live
 * authority. Borrow the callback owners until the command completion; release
 * after the controller's matching reply/stale/cancel/timeout, never while queued.
 * The guard pins the exact proof owner and published nonreused receipt. Owner
 * destruction refuses queued borrowers; withdraw/replace cannot revive an old
 * guard. Creation never invokes authorization or a debugger operation. */
TbSymbolRuntimeGuard_t *tb_symbol_runtime_guard_create(TbSymbolBudget_t *prepared,
    TbSymbolRuntimeImages_t *images, TbSymbolPreparedFact_t *fact, TbSymbolRuntimeBinding_t binding,
    uint64_t bytes, tb_symbol_runtime_context_fn current, tb_symbol_runtime_authorize_fn authorize,
    void *context);
/* Fits tb_gdb_request_guarded; revalidates without caching success. */
bool tb_symbol_runtime_guard_check(void *guard);
void tb_symbol_runtime_guard_destroy(TbSymbolRuntimeGuard_t *guard);

#endif // THE_BUGGER_SYMBOL_RUNTIME_H
