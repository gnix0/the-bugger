#ifndef THE_BUGGER_SYMBOL_RESULTS_H
#define THE_BUGGER_SYMBOL_RESULTS_H

#include "symbol/discovery.h"
#include "symbol/helper.h"
#include "symbol/query_scope.h"

typedef struct tb_symbol_results TbSymbolResults_t;

/* Shared frontend domains, never reset while a helper/job/query remains. All
 * dispatchers sharing this helper allocate request IDs from the same domain. */
typedef struct {
    uint64_t request;
    uint64_t handle;
} TbSymbolResultIds_t;

typedef struct {
    size_t members;
    size_t recipe_bytes;
} TbSymbolResultLimits_t;

typedef struct {
    TbSymbolHelper_t      *helper;
    TbSymbolArtifacts_t   *artifacts;
    TbSymbolEvidence_t    *evidence;
    TbSymbolBudget_t      *frontend;
    TbSymbolBudget_t      *construction;
    TbSymbolResultIds_t   *identities;
    TbSymbolResultLimits_t limits;
    uint64_t               consumer;
} TbSymbolResultsConfig_t;

/* One pane's frontend owner. Positive explicit capacities; policy supplies bounded startup
 * defaults. Construction is a descendant of frontend and follows its subsidiary
 * ceiling. Shared helper, registries, accounts and ID domain outlive this owner.
 * Never starts/restarts a worker or discovers/adopts an artifact. */
TbSymbolResults_t *tb_symbol_results_create(TbSymbolResultsConfig_t config);
/* Requires explicit close/cancel and serviced retirement. False keeps ownership. */
bool tb_symbol_results_destroy(TbSymbolResults_t *owner);
/* Explicit Search commit. On SUCCESS transfers a complete fixed scope, even an
 * empty one. Exact encoded BUILD recipes correspond one-for-one to its members.
 * Query identity must equal captured scope identity; process/handle/begin fields
 * are supplied internally. Recipes, their descriptor array and pattern bytes
 * remain borrowed immutable until prepared() or operation completion. Copying is
 * bounded in step, including complete raw names/origins and private root spelling.
 * A new accepted commit supersedes this pane's pending interest, not another
 * consumer. Busy/resource/shape rejection consumes neither scope nor old result. */
TbSymbolOutcome_e tb_symbol_results_commit(TbSymbolResults_t *owner, TbSymbolQueryScope_t *scope,
                                           const TbSymbolMatchText_t *recipes,
                                           TbSymbolDiscoveryWindow_t  query);
bool tb_symbol_results_prepared(const TbSymbolResults_t *owner);
/* Explicit Previous/Next/reconstruction request over the retained exact recipe.
 * A different helper generation or dropped index fails without hidden retry.
 * rebuild=true explicitly discards this plan's old handles and reconstructs all
 * selected inventories. Caller explicitly starts a replacement helper first.
 * Established sequence/total/canonical boundaries must match before publication. */
TbSymbolOutcome_e tb_symbol_results_navigate(TbSymbolResults_t *owner, uint64_t begin, bool rebuild);
void tb_symbol_results_cancel(TbSymbolResults_t *owner);
/* Call before artifact closure while support is still valid to retain labelled
 * historical display. Cancels pending work, retires recipes/scopes/backing leases
 * in bounded steps; historical windows never authorize navigation or actions.
 * Reopening cannot reactivate them. False preserves an already withdrawn result. */
bool tb_symbol_results_close(TbSymbolResults_t *owner);
/* Historical closure/cancellation only for plans containing this captured
 * context. Unrelated published and pending plans retain their state. */
void tb_symbol_results_close_context(TbSymbolResults_t *owner, uint64_t context);
/* Supporting malformed metadata/integrity loss withdraws display immediately;
 * reclamation is separate. No false historical retention of known invalid facts. */
void tb_symbol_results_withdraw(TbSymbolResults_t *owner);
/* One bounded frontend copy/import/decode/retirement/publication action. The
 * application's existing event loop pumps helper callbacks independently. */
TbSymbolOutcome_e tb_symbol_results_step(TbSymbolResults_t *owner);
/* Route exact consumer/request callbacks here; no helper reentry. A false result
 * retains its borrowed frame while step copies <=2048 bytes at a time. Resource
 * operations also require the matching release callback before evidence/publication. */
bool tb_symbol_results_receive(TbSymbolResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                               TbSymbolHelperResult_t result);
bool tb_symbol_results_released(TbSymbolResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                                uint64_t process_generation);
bool tb_symbol_results_view(const TbSymbolResults_t *owner, TbSymbolMergedView_t *view, bool *historical);
bool tb_symbol_results_row(const TbSymbolResults_t *owner, size_t ordinal, size_t *member,
                           TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row);
/* Scoped original coverage, never silently promoted after reconstruction. */
bool tb_symbol_results_coverage(const TbSymbolResults_t *owner, size_t member,
                                TbSymbolDiscoveryReceipt_t *receipt);

#endif // THE_BUGGER_SYMBOL_RESULTS_H
