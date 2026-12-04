#ifndef THE_BUGGER_SYMBOL_NATIVE_RESULTS_H
#define THE_BUGGER_SYMBOL_NATIVE_RESULTS_H

#include "symbol/native_profiles.h"
#include "symbol/results.h"

typedef struct tb_symbol_native_results TbSymbolNativeResults_t;

typedef struct {
    TbSymbolResultsConfig_t   operation;
    TbSymbolNativeProfiles_t *profiles;
    const char              *root;
    TbSymbolStorageKey_t      root_key;
} TbSymbolNativeResultsConfig_t;

typedef struct {
    TbSymbolArtifactCapture_t capture;
    uint64_t                 section;
} TbSymbolNativeBindRequest_t;

/* One pane's explicit binding request; shared runtime proof owner is separate.
 * No helper start/retry, discovery, target operation or authorization. Namespace,
 * accounts, profile manager and helper outlive pending work and retirement. */
TbSymbolNativeResults_t *tb_symbol_native_results_create(TbSymbolNativeResultsConfig_t config);
TbSymbolOutcome_e tb_symbol_native_results_request(TbSymbolNativeResults_t *owner,
    TbSymbolNativeBindRequest_t request);
bool tb_symbol_native_results_receive(TbSymbolNativeResults_t *owner, const TbSymbolWorkIdentity_t *work,
    TbSymbolHelperResult_t result);
bool tb_symbol_native_results_released(TbSymbolNativeResults_t *owner, const TbSymbolWorkIdentity_t *work,
    uint64_t generation);
TbSymbolOutcome_e tb_symbol_native_results_step(TbSymbolNativeResults_t *owner);
void tb_symbol_native_results_cancel(TbSymbolNativeResults_t *owner);
void tb_symbol_native_results_close(TbSymbolNativeResults_t *owner, uint64_t context);
bool tb_symbol_native_results_busy(const TbSymbolNativeResults_t *owner);
bool tb_symbol_native_results_destroy(TbSymbolNativeResults_t *owner);

#endif // THE_BUGGER_SYMBOL_NATIVE_RESULTS_H
