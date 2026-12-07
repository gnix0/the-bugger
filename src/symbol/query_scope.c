#include "symbol/query_scope.h"

#include <stdlib.h>

typedef struct query_primary {
    struct query_primary *next;
    uint64_t              context;
    size_t                references;
    bool                  registered;
} QueryPrimary_t;

typedef struct {
    QueryPrimary_t                  *primary;
    TbSymbolCompanionScopeCapture_t *inventory;
    uint64_t                         revision;
} QueryInventory_t;

typedef struct {
    TbSymbolCompanionScopeMember_t member;
    TbSymbolEvidenceFact_t        *evidence;
} QueryMember_t;

struct tb_symbol_query_scopes {
    TbSymbolArtifacts_t       *artifacts;
    TbSymbolCompanions_t      *companions;
    TbSymbolBudget_t          *account;
    TbSymbolQueryScopeLimits_t limits;
    QueryPrimary_t            *first;
    size_t                     primaries;
    size_t                     registrations;
    size_t                     captures;
    uint64_t                   revision;
};

struct tb_symbol_query_scope {
    TbSymbolQueryScopes_t    *owner;
    QueryInventory_t         *inventories;
    QueryMember_t            *members;
    TbSymbolWorkIdentity_t    request;
    TbSymbolCompanionOrigin_e origin;
    TbSymbolOutcome_e         outcome;
    uint64_t                  revision;
    size_t                    count;
    size_t                    primary_count;
    size_t                    cursor;
    size_t                    allocation;
    bool                      discarding;
};

static void *allocate(TbSymbolBudget_t *account, size_t bytes)
{
    if (!tb_symbol_budget_reserve(account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(account, bytes);

    return result;
}


TbSymbolQueryScopes_t *tb_symbol_query_scopes_create(TbSymbolArtifacts_t *artifacts,
    TbSymbolCompanions_t *companions, TbSymbolBudget_t *frontend, TbSymbolQueryScopeLimits_t limits)
{
    if (!artifacts || !companions || !frontend || !limits.primaries || !limits.captures)
        return NULL;

    TbSymbolQueryScopes_t *owner = allocate(frontend, sizeof(*owner));
    if (!owner)
        return NULL;

    owner->artifacts  = artifacts;
    owner->companions = companions;
    owner->account    = frontend;
    owner->limits     = limits;
    owner->revision   = 1;

    return owner;
}


bool tb_symbol_query_scopes_destroy(TbSymbolQueryScopes_t *owner)
{
    if (!owner)
        return true;
    if (owner->primaries || owner->captures)
        return false;

    TbSymbolBudget_t *account = owner->account;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(*owner));

    return true;
}


TbSymbolOutcome_e tb_symbol_query_scope_register(TbSymbolQueryScopes_t *owner, uint64_t context)
{
    if (!owner || !context)
        return TB_SYMBOL_MALFORMED;

    TbSymbolArtifactInfo_t info;
    if (!tb_symbol_artifact_info(owner->artifacts, context, &info) ||
        info.state != TB_SYMBOL_ARTIFACT_RETAINED) {
        return TB_SYMBOL_STALE;
    }

    QueryPrimary_t **link = &owner->first;
    while (*link && (*link)->context < context)
        link = &(*link)->next;
    if (*link && (*link)->context == context)
        return TB_SYMBOL_UNSUPPORTED;
    if (owner->primaries == owner->limits.primaries || owner->revision == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    QueryPrimary_t *primary = allocate(owner->account, sizeof(*primary));
    if (!primary)
        return TB_SYMBOL_RESOURCE_FAILURE;

    primary->context    = context;
    primary->references = 1;
    primary->registered = true;
    primary->next       = *link;
    *link               = primary;
    ++owner->primaries;
    ++owner->registrations;
    ++owner->revision;

    return TB_SYMBOL_SUCCESS;
}


static void release_primary(TbSymbolQueryScopes_t *owner, QueryPrimary_t *primary)
{
    if (!primary || --primary->references)
        return;

    free(primary);
    --owner->primaries;
    (void)tb_symbol_budget_release(owner->account, sizeof(*primary));
}


bool tb_symbol_query_scope_unregister(TbSymbolQueryScopes_t *owner, uint64_t context)
{
    if (!owner || !context || owner->revision == UINT64_MAX)
        return false;

    QueryPrimary_t **link = &owner->first;
    while (*link && (*link)->context != context)
        link = &(*link)->next;
    if (!*link)
        return false;

    QueryPrimary_t *primary = *link;
    *link = primary->next;
    primary->registered = false;
    --owner->registrations;
    ++owner->revision;
    release_primary(owner, primary);

    return true;
}


TbSymbolOutcome_e tb_symbol_query_scope_begin(TbSymbolQueryScopes_t *owner,
    TbSymbolQueryScopeRequest_t selection, TbSymbolQueryScope_t **result)
{
    uint64_t selected = selection.selected;
    TbSymbolCompanionOrigin_e origin = selection.origin;
    TbSymbolWorkIdentity_t request = selection.identity;

    if (!owner || !result || !request.request || !request.consumer ||
        !request.revision || !request.generation ||
        (origin != TB_SYMBOL_COMPANION_ORIGIN_ALL && origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY &&
         origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION)) {
        return TB_SYMBOL_MALFORMED;
    }
    if (owner->captures == owner->limits.captures)
        return TB_SYMBOL_RESOURCE_FAILURE;

    QueryPrimary_t *primary = owner->first;
    if (selected) {
        while (primary && primary->context != selected)
            primary = primary->next;
        if (!primary)
            return TB_SYMBOL_STALE;
    }

    size_t count = selected ? 1 : owner->registrations;
    size_t per_primary = sizeof(QueryInventory_t) + 2 * sizeof(QueryMember_t);
    if (count > (SIZE_MAX - sizeof(TbSymbolQueryScope_t)) / per_primary)
        return TB_SYMBOL_RESOURCE_FAILURE;

    size_t bytes = sizeof(TbSymbolQueryScope_t) + count * per_primary;
    TbSymbolQueryScope_t *scope = allocate(owner->account, bytes);
    if (!scope)
        return TB_SYMBOL_RESOURCE_FAILURE;

    scope->owner         = owner;
    scope->request       = request;
    scope->origin        = origin;
    scope->revision      = owner->revision;
    scope->allocation    = bytes;
    scope->inventories   = (QueryInventory_t *)(scope + 1);
    scope->members       = (QueryMember_t *)(scope->inventories + count);
    scope->outcome       = TB_SYMBOL_PENDING;
    ++owner->captures;

    for (size_t i = 0; i < count; ++i) {
        if (!primary || primary->references == SIZE_MAX) {
            scope->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            while (!tb_symbol_query_scope_discard(scope)) {}
            return TB_SYMBOL_RESOURCE_FAILURE;
        }
        TbSymbolArtifactInfo_t info;
        if (!tb_symbol_artifact_info(owner->artifacts, primary->context, &info) ||
            info.state != TB_SYMBOL_ARTIFACT_RETAINED) {
            while (!tb_symbol_query_scope_discard(scope)) {}
            return TB_SYMBOL_STALE;
        }

        QueryInventory_t *inventory = &scope->inventories[scope->primary_count++];
        inventory->primary  = primary;
        inventory->revision = info.revision;
        ++primary->references;
        primary = primary->next;
    }

    *result = scope;

    return TB_SYMBOL_SUCCESS;
}


TbSymbolOutcome_e tb_symbol_query_scope_step(TbSymbolQueryScope_t *scope)
{
    if (!scope || scope->discarding)
        return TB_SYMBOL_MALFORMED;
    if (scope->outcome != TB_SYMBOL_PENDING)
        return scope->outcome;
    if (scope->revision != scope->owner->revision) {
        scope->outcome = TB_SYMBOL_STALE;
        return scope->outcome;
    }

    if (scope->cursor < scope->primary_count) {
        QueryInventory_t *inventory = &scope->inventories[scope->cursor];
        TbSymbolArtifactInfo_t info;
        if (!tb_symbol_artifact_info(scope->owner->artifacts, inventory->primary->context, &info) ||
            info.state != TB_SYMBOL_ARTIFACT_RETAINED || info.revision != inventory->revision) {
            scope->outcome = TB_SYMBOL_STALE;
            return scope->outcome;
        }

        TbSymbolOutcome_e outcome = tb_symbol_companion_scope_capture(scope->owner->companions,
            inventory->primary->context, scope->origin, &inventory->inventory);
        if (outcome != TB_SYMBOL_SUCCESS) {
            scope->outcome = outcome;
            return outcome;
        }

        size_t count = tb_symbol_companion_scope_count(inventory->inventory);
        if (count > 2) {
            scope->outcome = TB_SYMBOL_MALFORMED;
            return scope->outcome;
        }
        for (size_t i = 0; i < count; ++i) {
            QueryMember_t *member = &scope->members[scope->count];
            if (!tb_symbol_companion_scope_member(inventory->inventory, i, &member->member)) {
                scope->outcome = TB_SYMBOL_STALE;
                return scope->outcome;
            }
            ++scope->count;
        }
        ++scope->cursor;
    } else {
        scope->outcome = TB_SYMBOL_SUCCESS;
        if (!tb_symbol_query_scope_current(scope))
            scope->outcome = TB_SYMBOL_STALE;
    }

    return scope->outcome;
}


bool tb_symbol_query_scope_current(const TbSymbolQueryScope_t *scope)
{
    if (!scope || scope->discarding || scope->outcome != TB_SYMBOL_SUCCESS)
        return false;

    for (size_t i = 0; i < scope->primary_count; ++i) {
        if (!scope->inventories[i].primary->registered ||
            !tb_symbol_companion_scope_current(scope->inventories[i].inventory)) {
            return false;
        }
    }
    for (size_t i = 0; i < scope->count; ++i) {
        if (scope->members[i].evidence && !tb_symbol_evidence_current(scope->members[i].evidence))
            return false;
    }

    return true;
}


bool tb_symbol_query_scope_count(const TbSymbolQueryScope_t *scope, size_t *count)
{
    if (!count || !tb_symbol_query_scope_current(scope))
        return false;

    *count = scope->count;

    return true;
}


bool tb_symbol_query_scope_member(const TbSymbolQueryScope_t *scope, size_t index,
    TbSymbolCompanionScopeMember_t *member)
{
    if (!member || !tb_symbol_query_scope_current(scope) || index >= scope->count)
        return false;

    *member = scope->members[index].member;

    return true;
}


bool tb_symbol_query_scope_request(const TbSymbolQueryScope_t *scope, TbSymbolWorkIdentity_t *request)
{
    if (!request || !tb_symbol_query_scope_current(scope))
        return false;

    *request = scope->request;

    return true;
}


static bool same_content(TbSymbolArtifactCapture_t left, TbSymbolArtifactCapture_t right)
{
    return left.context == right.context && left.content == right.content &&
           left.content_revision == right.content_revision && left.slot == right.slot &&
           left.backing.bytes == right.backing.bytes && left.backing.key.device == right.backing.key.device &&
           left.backing.key.inode == right.backing.key.inode;
}


TbSymbolOutcome_e tb_symbol_query_scope_bind(TbSymbolQueryScope_t *scope, size_t index,
    TbSymbolEvidenceFact_t *fact)
{
    if (!scope || !fact)
        return TB_SYMBOL_MALFORMED;
    if (!tb_symbol_query_scope_current(scope))
        return TB_SYMBOL_STALE;
    if (index >= scope->count)
        return TB_SYMBOL_MALFORMED;
    if (scope->members[index].evidence)
        return TB_SYMBOL_UNSUPPORTED;

    TbSymbolEvidencePlan_t plan;
    const TbSymbolEvidenceClaim_t *claims;
    size_t count;
    if (!tb_symbol_evidence_view(fact, &plan, &claims, &count) ||
        !same_content(plan.capture, scope->members[index].member.capture)) {
        return TB_SYMBOL_STALE;
    }

    bool inventory = false;
    for (size_t i = 0; i < count; ++i)
        inventory = inventory || claims[i].kind == TB_SYMBOL_CLAIM_DISCOVERY_INVENTORY;
    if (!inventory)
        return TB_SYMBOL_UNSUPPORTED;
    if (!tb_symbol_evidence_retain(fact))
        return TB_SYMBOL_RESOURCE_FAILURE;

    scope->members[index].evidence = fact;

    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_query_scope_evidenced(const TbSymbolQueryScope_t *scope)
{
    if (!tb_symbol_query_scope_current(scope))
        return false;

    for (size_t i = 0; i < scope->count; ++i) {
        if (!scope->members[i].evidence)
            return false;
    }

    return true;
}


bool tb_symbol_query_scope_evidence(const TbSymbolQueryScope_t *scope, size_t index,
    TbSymbolEvidenceFact_t **fact)
{
    if (!fact || !tb_symbol_query_scope_current(scope) || index >= scope->count ||
        !scope->members[index].evidence) {
        return false;
    }

    *fact = scope->members[index].evidence;

    return true;
}


void tb_symbol_query_scope_cancel(TbSymbolQueryScope_t *scope)
{
    if (scope)
        scope->outcome = TB_SYMBOL_CANCELLED;
}


bool tb_symbol_query_scope_discard(TbSymbolQueryScope_t *scope)
{
    if (!scope)
        return true;

    scope->discarding = true;
    if (scope->count) {
        tb_symbol_evidence_release(scope->members[--scope->count].evidence);
        return false;
    }
    if (scope->primary_count) {
        QueryInventory_t *inventory = &scope->inventories[--scope->primary_count];
        tb_symbol_companion_scope_release(inventory->inventory);
        release_primary(scope->owner, inventory->primary);
        return false;
    }

    TbSymbolQueryScopes_t *owner = scope->owner;
    size_t bytes = scope->allocation;
    free(scope);
    --owner->captures;
    (void)tb_symbol_budget_release(owner->account, bytes);

    return true;
}


bool tb_symbol_query_scope_contains(const TbSymbolQueryScope_t *scope, uint64_t context)
{
    if (!scope || !context || scope->discarding)
        return false;

    for (size_t i = 0; i < scope->primary_count; ++i) {
        if (scope->inventories[i].primary && scope->inventories[i].primary->context == context)
            return true;
    }
    for (size_t i = 0; i < scope->count; ++i) {
        if (scope->members[i].member.capture.context == context)
            return true;
    }

    return false;
}
