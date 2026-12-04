#ifndef THE_BUGGER_SYMBOL_QUERY_SCOPE_H
#define THE_BUGGER_SYMBOL_QUERY_SCOPE_H

#include "symbol/companion.h"
#include "symbol/evidence.h"

typedef struct tb_symbol_query_scopes TbSymbolQueryScopes_t;
typedef struct tb_symbol_query_scope TbSymbolQueryScope_t;

typedef struct {
    size_t primaries;
    size_t captures;
} TbSymbolQueryScopeLimits_t;

typedef struct {
    uint64_t                  selected;
    TbSymbolCompanionOrigin_e origin;
    TbSymbolWorkIdentity_t    identity;
} TbSymbolQueryScopeRequest_t;

/* Explicit frontend inventory of independently opened primary contexts. Private
 * companion contexts never enter this set. Registration follows explicit Open;
 * this module never enumerates paths, admits artifacts or submits helper work.
 * Required positive capacities have bounded startup defaults in policy. Registry,
 * companions, accounts and retained evidence outlive their dependent captures. */
TbSymbolQueryScopes_t *tb_symbol_query_scopes_create(TbSymbolArtifacts_t *artifacts,
    TbSymbolCompanions_t *companions, TbSymbolBudget_t *frontend, TbSymbolQueryScopeLimits_t limits);
bool tb_symbol_query_scopes_destroy(TbSymbolQueryScopes_t *owner);
TbSymbolOutcome_e tb_symbol_query_scope_register(TbSymbolQueryScopes_t *owner, uint64_t context);
/* Removes future membership, immediately invalidates existing dependent captures.
 * Does not close an artifact or a companion, mutate evidence, or cancel a worker. */
bool tb_symbol_query_scope_unregister(TbSymbolQueryScopes_t *owner, uint64_t context);
/* selected=0 captures All Open; otherwise exactly that registered context. Capture
 * a complete fixed set in increasing context order, including inventory revisions
 * and explicit origin narrowing. An empty All Open set is valid. Arrays reserve
 * actual membership, never the configured ceiling. No member prefix is exposed. */
TbSymbolOutcome_e tb_symbol_query_scope_begin(TbSymbolQueryScopes_t *owner,
    TbSymbolQueryScopeRequest_t request, TbSymbolQueryScope_t **scope);
/* At most one primary inventory capture per call. Registration changes while
 * construction runs make the candidate stale; new arrivals after SUCCESS do not
 * enter or invalidate it. Any required inventory failure fails the whole capture. */
TbSymbolOutcome_e tb_symbol_query_scope_step(TbSymbolQueryScope_t *scope);
/* Captured primary or physical inventory membership, including an empty narrowed
 * inventory. No currentness/authority claim; useful before explicit closure. */
bool tb_symbol_query_scope_contains(const TbSymbolQueryScope_t *scope, uint64_t context);
bool tb_symbol_query_scope_current(const TbSymbolQueryScope_t *scope);
bool tb_symbol_query_scope_count(const TbSymbolQueryScope_t *scope, size_t *count);
bool tb_symbol_query_scope_member(const TbSymbolQueryScope_t *scope, size_t index,
    TbSymbolCompanionScopeMember_t *member);
bool tb_symbol_query_scope_request(const TbSymbolQueryScope_t *scope, TbSymbolWorkIdentity_t *request);
/* Attach an exact immutable discovery-inventory evidence group once per member.
 * The fact must explicitly claim DISCOVERY_INVENTORY for this content/context;
 * its complete/partial/unsupported coverage remains visible, never upgraded here.
 * Neither binding nor evidenced establishes action/runtime authority or Search
 * completeness beyond the producer's scoped claims. No implicit replacement. */
TbSymbolOutcome_e tb_symbol_query_scope_bind(TbSymbolQueryScope_t *scope, size_t index,
    TbSymbolEvidenceFact_t *fact);
/* Every member has a current bound group, not proof that a particular query's
 * required claims were examined. The coordinator checks those exact requirements. */
bool tb_symbol_query_scope_evidenced(const TbSymbolQueryScope_t *scope);
bool tb_symbol_query_scope_evidence(const TbSymbolQueryScope_t *scope, size_t index,
    TbSymbolEvidenceFact_t **fact);
/* Revoke candidate/member access immediately. Worker/interest retirement remains
 * with the coordinator; destruction releases at most one inventory/evidence group
 * or registration reference per call. False means charged ownership remains. */
void tb_symbol_query_scope_cancel(TbSymbolQueryScope_t *scope);
bool tb_symbol_query_scope_discard(TbSymbolQueryScope_t *scope);

#endif // THE_BUGGER_SYMBOL_QUERY_SCOPE_H
