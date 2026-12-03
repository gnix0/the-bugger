#ifndef THE_BUGGER_BREAKPOINTS_H
#define THE_BUGGER_BREAKPOINTS_H

#include "gdb/controller.h"
#include "session/setup.h"
#include "symbol/runtime_images.h"
#include <sys/types.h>

enum { TB_BREAK_ROWS = 256 };

typedef enum {
    TB_WATCH_CHANGE,
    TB_WATCH_READ,
    TB_WATCH_ACCESS,
    TB_WATCH_MODES
} TbWatchMode_e;

typedef struct {
    char          id[32];
    char          parent[32];
    char          type[64];
    char          address[48];
    char          file[4096];
    char          location[8193];
    char          condition[512];
    char          unsupported[192];
    unsigned      line;
    unsigned      ignore;
    uint64_t      hits;
    bool          enabled;
    bool          pending;
    bool          multiple;
    bool          hardware;
    bool          temporary;
    bool          child;
    bool          watchpoint;
    bool          definition_complete;
    TbWatchMode_e watch_mode;
} TbBreakpoint_t;

typedef struct tb_breakpoints TbBreakpoints_t;

typedef struct {
    uint64_t       identity;
    TbSetupMapping_t mapping;
    char           location[8193];
    char           source[4096];
    char           condition[512];
    unsigned       line;
    unsigned       ignore;
    bool           enabled;
    bool           ignore_set;
    bool           hardware;
} TbBreakDefinition_t;

/* Configured frontend intent, independent of hits/remaining backend counts.
 * Backend-only entries are excluded until explicitly imported. */
size_t tb_break_definition_count(const TbBreakpoints_t *breakpoints);
const TbBreakDefinition_t *tb_break_definition(const TbBreakpoints_t *breakpoints, size_t index);
bool tb_break_definitions_ready(const TbBreakpoints_t *breakpoints);
void tb_break_interlock(TbBreakpoints_t *breakpoints, bool active);
void tb_break_definition_reserve(TbBreakpoints_t *breakpoints, size_t retained);

typedef enum {
    TB_RESTORE_PENDING,
    TB_RESTORE_AWAITING_STOP,
    TB_RESTORE_ADDRESS,
    TB_RESTORE_CREATING,
    TB_RESTORE_CONFIGURING,
    TB_RESTORE_VERIFYING,
    TB_RESTORE_INSTALLED,
    TB_RESTORE_UNRESOLVED,
    TB_RESTORE_UNCERTAIN,
    TB_RESTORE_DRAFT
} TbBreakRestoreState_e;

typedef struct {
    uint64_t              id;
    uint64_t              identity;
    TbBreakRestoreState_e state;
    char                  backend[32];
    char                  reason[192];
} TbBreakRestoration_t;

/* Runtime progress and backend IDs are never serialized. One bounded operation
 * at a time, disabled insertion and attribute verification before enable. */
bool tb_break_restore(TbBreakpoints_t *breakpoints, const TbSetupBreak_t *definition, bool address_approved);
const TbBreakRestoration_t *tb_break_restoration(const TbBreakpoints_t *breakpoints, uint64_t identity);
bool tb_break_restoration_active(const TbBreakpoints_t *breakpoints);
bool tb_break_restoration_uncertain(const TbBreakpoints_t *breakpoints);
void tb_break_restore_cancel(TbBreakpoints_t *breakpoints);
bool tb_break_reconcile(TbBreakpoints_t *breakpoints);
bool tb_break_literal(const TbSetupBreak_t *definition, uint64_t *address);
bool tb_break_importable(const TbBreakpoints_t *breakpoints, const char *id, TbBreakDefinition_t *definition);
const char *tb_break_conflict(const TbBreakpoints_t *breakpoints, size_t definition);
bool tb_break_discard_intent(TbBreakpoints_t *breakpoints, uint64_t identity);
bool tb_break_managed(const TbBreakpoints_t *breakpoints, const char *id);
bool tb_break_review_intent(TbBreakpoints_t *breakpoints, const char *id,
                            const TbBreakDefinition_t *definition);
bool tb_break_restore_draft(TbBreakpoints_t *breakpoints, uint64_t identity, const char *backend);
bool tb_break_owned(const TbBreakpoints_t *breakpoints, const char *backend);
void tb_break_restore_forget(TbBreakpoints_t *breakpoints, uint64_t identity);
const char *tb_break_restore_state(TbBreakRestoreState_e state);
typedef struct {
    const char *text;
    const char *source;
    unsigned    line;
} TbBreakLocation_t;

/* Shared frontend consumer allocation; charge once while retained. */
size_t tb_break_storage_bytes(void);
TbBreakpoints_t *tb_break_create(TbGdb_t *gdb);
void tb_break_destroy(TbBreakpoints_t *breakpoints);
void tb_break_reset(TbBreakpoints_t *breakpoints);
bool tb_break_event(TbBreakpoints_t *breakpoints, const TbGdbEvent_t *event);
void tb_break_native(TbBreakpoints_t *breakpoints, pid_t pid);
void tb_break_pump(TbBreakpoints_t *breakpoints);
void tb_break_refresh(TbBreakpoints_t *breakpoints);
bool tb_break_busy(const TbBreakpoints_t *breakpoints);
/* Native work is reconciled by the Console fence; unrelated mutations must settle. */
bool tb_break_console_ready(const TbBreakpoints_t *breakpoints);
size_t tb_break_count(const TbBreakpoints_t *breakpoints);
const TbBreakpoint_t *tb_break_row(const TbBreakpoints_t *breakpoints, size_t row);
uint64_t tb_break_revision(const TbBreakpoints_t *breakpoints);
const char *tb_break_message(const TbBreakpoints_t *breakpoints);
bool tb_break_ready(const TbBreakpoints_t *breakpoints);
bool tb_break_add(TbBreakpoints_t *breakpoints, const char *location, bool hardware);
bool tb_break_add_at(TbBreakpoints_t *breakpoints, TbBreakLocation_t location, bool hardware);
/* Deliberate creation can read target storage. Never called automatically.
 * Execution stays blocked until hardware type is verified or fallback removed. */
bool tb_break_watch(TbBreakpoints_t *breakpoints, const char *expression, TbWatchMode_e mode);
bool tb_break_watch_address(TbBreakpoints_t *breakpoints, uint64_t address, unsigned bytes,
                            TbWatchMode_e mode);
const char *tb_break_watch_mode(TbWatchMode_e mode);
bool tb_break_remove(TbBreakpoints_t *breakpoints, const char *id);
bool tb_break_enable(TbBreakpoints_t *breakpoints, const char *id, bool enabled);
bool tb_break_condition(TbBreakpoints_t *breakpoints, const char *id, const char *condition);
bool tb_break_ignore(TbBreakpoints_t *breakpoints, const char *id, const char *count);
/* Temporary run-to state is owned separately, removed on ANY intervening stop,
 * resume failure or cancellation. Never change an existing user breakpoint. */
bool tb_break_run_to(TbBreakpoints_t *breakpoints, const char *location, const char *thread);
bool tb_break_run_at(TbBreakpoints_t *breakpoints, TbBreakLocation_t location, const char *thread);
const TbBreakpoint_t *tb_break_at(const TbBreakpoints_t *breakpoints, const char *path, unsigned line,
                                  const char *address);

enum { TB_BREAK_NATIVE_SETS = TB_BREAK_ROWS };

typedef struct {
    TbSymbolRuntimeImages_t *images;
    TbSymbolRuntimeBinding_t binding;
    TbSymbolRuntimeContext_t current;
    uint64_t                 profile;
    bool                     loader_qualified;
} TbNativeBreakProof_t;

typedef bool (*tb_native_break_prepare_fn)(void *context, const TbSymbolPreparedView_t *selection,
                                           TbNativeBreakProof_t *proof);
/* Metadata-only exact compiled-row producer. It retains all returned facts
 * until this callback's caller has independently retained them. Complete scope
 * only: no prefix on exhaustion. proposed_line differing from requested_line
 * requires a separately reviewed explicit confirmation. */
typedef bool (*tb_native_break_source_fn)(void *context, const TbSymbolPreparedView_t *source,
                                          uint64_t requested_line, TbSymbolPreparedFact_t **facts,
                                          size_t capacity, size_t *count, uint64_t *proposed_line);

typedef struct {
    tb_native_break_prepare_fn prepare;
    tb_native_break_source_fn  source;
    /* Supplies metadata identity while running too; never grants stopped access. */
    tb_symbol_runtime_context_fn current;
    void                        *context;
} TbNativeBreakAdapter_t;

typedef enum {
    TB_NATIVE_BREAK_UNAVAILABLE,
    TB_NATIVE_BREAK_PENDING,
    TB_NATIVE_BREAK_DISABLED,
    TB_NATIVE_BREAK_INSTALLED,
    TB_NATIVE_BREAK_RETIRING,
    TB_NATIVE_BREAK_RETIRED,
    TB_NATIVE_BREAK_FAILED,
    TB_NATIVE_BREAK_UNCERTAIN
} TbNativeBreakState_e;

typedef struct {
    TbSymbolRecordId_t   record;
    uint64_t             context;
    uint64_t             identity;
    uint64_t             set;
    uint64_t             address;
    unsigned             ignore;
    TbNativeBreakState_e state;
    char                 backend[32];
    bool                 hardware;
    bool                 run_to;
    const char          *reason;
} TbNativeBreakView_t;

typedef struct {
    TbSymbolPreparedFact_t        *source;
    TbSymbolPreparedFact_t *const *facts;
    size_t                         count;
    const char                    *thread;
    unsigned                       ignore;
    const unsigned                *ignore_counts;
    bool                           hardware;
    bool                           run_to;
} TbNativeBreakRequest_t;

typedef struct {
    TbSymbolPreparedFact_t *source;
    uint64_t               line;
    uint64_t               confirmed_line;
    TbNativeBreakRequest_t  options;
} TbNativeSourceRequest_t;

typedef struct {
    uint64_t identity;
    unsigned ignore;
} TbNativeBreakIgnore_t;

/* No default qualified producer. Exact inert intent remains independently
 * owned after unsupported binding, failed mutation or retirement. Arrays and
 * guards are charged to the selected facts' shared prepared account. */
void tb_break_native_adapter(TbBreakpoints_t *breakpoints, TbNativeBreakAdapter_t adapter);
bool tb_break_native_add(TbBreakpoints_t *breakpoints, TbNativeBreakRequest_t request, uint64_t *set);
typedef struct {
    TbSymbolPreparedFact_t *facts[TB_BREAK_ROWS];
    size_t                 count;
    uint64_t               line;
} TbNativeSourceFacts_t;

/* Metadata only; borrowed facts retain the producer's callback lifetime.
 * Failure publishes no set. A nearby line remains an explicit proposal. */
bool tb_break_native_source_facts(TbBreakpoints_t *breakpoints, TbNativeSourceRequest_t request,
    TbNativeSourceFacts_t *result);
bool tb_break_native_source(TbBreakpoints_t *breakpoints, TbNativeSourceRequest_t request,
    uint64_t *set, uint64_t *proposed_line);
bool tb_break_native_supported(const TbBreakpoints_t *breakpoints);
bool tb_break_native_source_supported(const TbBreakpoints_t *breakpoints);
uint64_t tb_break_native_source_find(const TbBreakpoints_t *breakpoints, TbSymbolPreparedFact_t *source,
                                     uint64_t line);
bool tb_break_native_ignore(TbBreakpoints_t *breakpoints, TbNativeBreakIgnore_t request);
size_t tb_break_native_count(const TbBreakpoints_t *breakpoints);
bool tb_break_native_view(const TbBreakpoints_t *breakpoints, size_t ordinal, TbNativeBreakView_t *view);
/* Retained logical selection, never an installation address or ownership grant. */
TbSymbolPreparedFact_t *tb_break_native_fact(TbBreakpoints_t *breakpoints, size_t ordinal,
    TbSymbolPreparedFact_t **source);
bool tb_break_native_retire(TbBreakpoints_t *breakpoints, uint64_t set);
bool tb_break_native_forget(TbBreakpoints_t *breakpoints, uint64_t set);
bool tb_break_native_reconcile(TbBreakpoints_t *breakpoints);
size_t tb_break_native_omissions(const TbBreakpoints_t *breakpoints);

#endif // THE_BUGGER_BREAKPOINTS_H
