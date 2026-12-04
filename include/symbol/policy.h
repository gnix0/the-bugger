#ifndef THE_BUGGER_SYMBOL_POLICY_H
#define THE_BUGGER_SYMBOL_POLICY_H

#include "symbol/results.h"
#include "symbol/dwarf_callable.h"

/* Startup constructor capacities for the implemented metadata owners. They are
 * ceilings, not reservations or a promise that all maxima fit simultaneously.
 * Actual allocations also satisfy the existing aggregate/subsidiary accounts.
 * Callers may select different positive capacities before creating those owners;
 * these internal C interfaces introduce no stable external configuration ABI. */
typedef struct {
    TbSymbolResultLimits_t     results;
    TbSymbolQueryScopeLimits_t scopes;
    TbSymbolEvidenceLimits_t   evidence;
    TbSymbolCompanionLimits_t  companions;
} TbSymbolFrontendLimits_t;

void tb_symbol_frontend_limits_defaults(TbSymbolFrontendLimits_t *limits);
/* Initialize an inert recipe with measured bounded metadata capacities. Exact
 * identity, backing, origin, provenance and section roles remain unset: the
 * caller must supply them explicitly before encoding/admission. No I/O. */
void tb_symbol_discovery_defaults(TbSymbolDiscoveryBuild_t *request);
/* The descriptive type/parameter/signature profile is also inert until its
 * exact validated sources, semantic context and physical selection are supplied. */
void tb_symbol_callable_defaults(TbSymbolDwarfCallableRequest_t *request);

#endif // THE_BUGGER_SYMBOL_POLICY_H
