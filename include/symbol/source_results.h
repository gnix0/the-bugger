#ifndef THE_BUGGER_SYMBOL_SOURCE_RESULTS_H
#define THE_BUGGER_SYMBOL_SOURCE_RESULTS_H

#include "symbol/prepared.h"
#include "symbol/results.h"
#include "symbol/source_locations_wire.h"

typedef struct tb_symbol_source_results TbSymbolSourceResults_t;

typedef struct {
    TbSymbolPreparedFact_t *source;
    TbSymbolMatchText_t     recipe;
    uint64_t               line;
    size_t                 capacity;
} TbSymbolSourceResultsRequest_t;

/* One explicit compiled-location request and one immutable complete row set per
 * pane. No runtime binding, target access or nearby-line consent. Accounts,
 * helper, prepared owner and artifact/evidence registries outlive this owner. */
TbSymbolSourceResults_t *tb_symbol_source_results_create(TbSymbolResultsConfig_t config,
    TbSymbolPrepared_t *prepared);
TbSymbolOutcome_e tb_symbol_source_results_request(TbSymbolSourceResults_t *owner,
    TbSymbolSourceResultsRequest_t request);
TbSymbolOutcome_e tb_symbol_source_results_step(TbSymbolSourceResults_t *owner);
bool tb_symbol_source_results_receive(TbSymbolSourceResults_t *owner, const TbSymbolWorkIdentity_t *work,
    TbSymbolHelperResult_t result);
bool tb_symbol_source_results_released(TbSymbolSourceResults_t *owner, const TbSymbolWorkIdentity_t *work,
    uint64_t generation);
void tb_symbol_source_results_cancel(TbSymbolSourceResults_t *owner);
void tb_symbol_source_results_close(TbSymbolSourceResults_t *owner, uint64_t context);
/* Metadata-only borrowed complete set for the exact original Source identity and
 * requested line. Caller retains returned facts before any owner transition.
 * Insufficient capacity changes no output; no unchecked prefix is available. */
bool tb_symbol_source_results_facts(const TbSymbolSourceResults_t *owner,
    const TbSymbolPreparedView_t *source,
    uint64_t line, TbSymbolPreparedFact_t **facts, size_t capacity, size_t *count, uint64_t *proposed_line);
bool tb_symbol_source_results_busy(const TbSymbolSourceResults_t *owner);
bool tb_symbol_source_results_destroy(TbSymbolSourceResults_t *owner);

#endif // THE_BUGGER_SYMBOL_SOURCE_RESULTS_H
