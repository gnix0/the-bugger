#ifndef THE_BUGGER_SYMBOL_DETAIL_RESULTS_H
#define THE_BUGGER_SYMBOL_DETAIL_RESULTS_H

#include "symbol/record_details.h"
#include "symbol/results.h"

typedef struct tb_symbol_detail_results TbSymbolDetailResults_t;

/* Per-pane independently owned full metadata. Uses the shared result identity
 * domain, accounts and evidence registry. Construction is inert; request copies
 * the exact already-encoded BUILD recipe (at most 64 KiB including the record
 * prefix) and pins the captured backing before helper admission. One pending
 * operation; Busy/resource failure keeps old facts. */
TbSymbolDetailResults_t *tb_symbol_detail_results_create(TbSymbolResultsConfig_t config);
TbSymbolOutcome_e tb_symbol_detail_results_request(TbSymbolDetailResults_t  *owner,
                                                   TbSymbolArtifactCapture_t capture,
                                                   TbSymbolRecordId_t record, TbSymbolMatchText_t recipe);
TbSymbolOutcome_e tb_symbol_detail_results_step(TbSymbolDetailResults_t *owner);
bool tb_symbol_detail_results_receive(TbSymbolDetailResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                                      TbSymbolHelperResult_t result);
bool tb_symbol_detail_results_released(TbSymbolDetailResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                                       uint64_t generation);
void tb_symbol_detail_results_cancel(TbSymbolDetailResults_t *owner);
void tb_symbol_detail_results_close(TbSymbolDetailResults_t *owner, uint64_t context);
void tb_symbol_detail_results_withdraw(TbSymbolDetailResults_t *owner, uint64_t context);
bool tb_symbol_detail_results_view(const TbSymbolDetailResults_t *owner, TbSymbolDetailView_t *view,
                                   bool *historical);
/* Retained scoped support for an explicit dependent consumer; caller releases. */
TbSymbolEvidenceFact_t *tb_symbol_detail_results_support(const TbSymbolDetailResults_t *owner);
bool tb_symbol_detail_results_source(const TbSymbolDetailResults_t *owner, size_t ordinal,
                                     TbSymbolDetailSource_t *source);
bool tb_symbol_detail_results_relation(const TbSymbolDetailResults_t *owner, size_t ordinal,
                                       TbSymbolDetailRelation_t *relation);
bool tb_symbol_detail_results_inline(const TbSymbolDetailResults_t *owner, size_t ordinal,
                                     TbSymbolDetailInline_t *instance);
/* Requires cancellation and matching release/reap service before destruction.
 * Full snapshots/evidence survive helper cache loss, never metadata invalidation. */
bool tb_symbol_detail_results_destroy(TbSymbolDetailResults_t *owner);

#endif // THE_BUGGER_SYMBOL_DETAIL_RESULTS_H
