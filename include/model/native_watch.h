#ifndef THE_BUGGER_NATIVE_WATCH_H
#define THE_BUGGER_NATIVE_WATCH_H

#include "model/context.h"
#include "symbol/runtime_images.h"

typedef enum {
    TB_NATIVE_WATCH_READ,
    TB_NATIVE_WATCH_WRITE,
    TB_NATIVE_WATCH_VERIFY
} TbNativeWatchOperation_e;

typedef struct {
    TbSymbolRuntimeImages_t  *images;
    TbSymbolRuntimeBinding_t  binding;
    TbSymbolRuntimeContext_t  current;
    uint64_t                  representation;
    bool                      octets;
    bool                      twos_complement;
    bool                      ieee_binary32;
    bool                      ieee_binary64;
    bool                      ordinary_pointer;
} TbNativeWatchProof_t;

/* Qualified adapter only. prepare/current/authorize are metadata-only: no MI,
 * filesystem lookup, evaluation or target access. prepare selects a unique
 * instance plus positively established representation; size/OS/name alone is
 * insufficient. authorize checks the complete ordinary-memory range and exact
 * explicit operation, including writable proof for writes. It must revalidate
 * representation evidence at admission and final transmission. MMIO cannot use
 * this generic byte adapter. Callback owners survive pending completions. */
typedef bool (*tb_native_watch_prepare_fn)(void *user, const TbSymbolPreparedView_t *selection,
    TbNativeWatchOperation_e operation, TbNativeWatchProof_t *proof);
typedef bool (*tb_native_watch_authorize_fn)(void *user, const TbSymbolRuntimeLocation_t *location,
    TbNativeWatchOperation_e operation, uint64_t representation);

typedef struct {
    tb_native_watch_prepare_fn   prepare;
    tb_symbol_runtime_context_fn current;
    tb_native_watch_authorize_fn authorize;
    void                        *user;
} TbNativeWatchAdapter_t;

typedef enum {
    TB_NATIVE_EDIT_NONE,
    TB_NATIVE_EDIT_REVIEW,
    TB_NATIVE_EDIT_PENDING,
    TB_NATIVE_EDIT_ACKNOWLEDGED,
    TB_NATIVE_EDIT_UNCERTAIN
} TbNativeWatchEdit_e;

typedef struct {
    char                 value[1024];
    char                 type[96];
    char                 error[192];
    unsigned char        raw[TB_SYMBOL_SCALAR_BYTES];
    size_t               raw_bytes;
    bool                 fresh;
    bool                 changed;
    bool                 pending;
    bool                 verified;
    TbNativeWatchEdit_e   edit;
    TbSymbolOutcome_e     outcome;
} TbNativeWatchView_t;

typedef struct tb_native_watch TbNativeWatch_t;

/* Inert exact selection. Retains facts and charges their prepared account. No
 * live binding, authorization or operation follows from creating an intent. */
TbNativeWatch_t *tb_native_watch_create(TbGdb_t *gdb, TbContext_t *context,
    TbSymbolPreparedFact_t *fact, TbNativeWatchAdapter_t adapter);
/* Refuses a queued borrower unless its GDB is disconnected. */
bool tb_native_watch_destroy(TbNativeWatch_t *watch);
/* After previous session shutdown: preserve exact intent, revoke live state. */
bool tb_native_watch_reset(TbNativeWatch_t *watch);
void tb_native_watch_adapter(TbNativeWatch_t *watch, TbNativeWatchAdapter_t adapter);
bool tb_native_watch_read(TbNativeWatch_t *watch);
const char *tb_native_watch_unavailable(const TbNativeWatch_t *watch);
bool tb_native_watch_format(TbNativeWatch_t *watch, unsigned base);
bool tb_native_watch_edit_begin(TbNativeWatch_t *watch);
bool tb_native_watch_edit_apply(TbNativeWatch_t *watch, const char *input);
void tb_native_watch_edit_cancel(TbNativeWatch_t *watch);
bool tb_native_watch_edit_reconcile(TbNativeWatch_t *watch);
bool tb_native_watch_view(const TbNativeWatch_t *watch, TbNativeWatchView_t *view);
TbSymbolPreparedFact_t *tb_native_watch_fact(TbNativeWatch_t *watch);
uint64_t tb_native_watch_revision(const TbNativeWatch_t *watch);
const char *tb_native_watch_error(const TbNativeWatch_t *watch);
bool tb_native_watch_identity(const TbNativeWatch_t *watch, TbSymbolPreparedView_t *selection);
bool tb_native_watch_busy(const TbNativeWatch_t *watch);
bool tb_native_watch_inflight(const TbNativeWatch_t *watch);
bool tb_native_watch_event(TbNativeWatch_t *watch, const TbGdbEvent_t *event);
void tb_native_watch_pump(TbNativeWatch_t *watch);

#endif // THE_BUGGER_NATIVE_WATCH_H
