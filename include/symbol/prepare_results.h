#ifndef THE_BUGGER_SYMBOL_PREPARE_RESULTS_H
#define THE_BUGGER_SYMBOL_PREPARE_RESULTS_H

#include "symbol/prepared.h"
#include "symbol/results.h"

typedef struct tb_symbol_prepare_results TbSymbolPrepareResults_t;

TbSymbolPrepareResults_t *tb_symbol_prepare_results_create(TbSymbolResultsConfig_t config,
                                                           TbSymbolPrepared_t     *prepared);
TbSymbolOutcome_e tb_symbol_prepare_results_request(TbSymbolPrepareResults_t *owner,
                                                    TbSymbolArtifactCapture_t capture,
                                                    TbSymbolRecordId_t record, TbSymbolMatchText_t recipe,
                                                    TbSymbolPrepareAction_e action);
TbSymbolOutcome_e tb_symbol_prepare_results_step(TbSymbolPrepareResults_t *owner);
bool tb_symbol_prepare_results_receive(TbSymbolPrepareResults_t *owner, const TbSymbolWorkIdentity_t *work,
                                       TbSymbolHelperResult_t result);
bool tb_symbol_prepare_results_released(TbSymbolPrepareResults_t *owner, const TbSymbolWorkIdentity_t *work,
                                        uint64_t generation);
void tb_symbol_prepare_results_cancel(TbSymbolPrepareResults_t *owner);
void tb_symbol_prepare_results_close(TbSymbolPrepareResults_t *owner, uint64_t context);
void tb_symbol_prepare_results_withdraw(TbSymbolPrepareResults_t *owner, uint64_t context);
/* A separately retained immutable fact; release after consumer interest ends.
 * Query replacement/worker restart does not retarget it. No runtime eligibility
 * or access permission follows from obtaining this handle. */
TbSymbolPreparedFact_t *tb_symbol_prepare_results_fact(const TbSymbolPrepareResults_t *owner);
bool tb_symbol_prepare_results_busy(const TbSymbolPrepareResults_t *owner);
bool tb_symbol_prepare_results_destroy(TbSymbolPrepareResults_t *owner);

#endif // THE_BUGGER_SYMBOL_PREPARE_RESULTS_H
