#include "symbol/evidence.h"

#include <stdlib.h>

struct tb_symbol_evidence {
    TbSymbolArtifacts_t      *artifacts;
    TbSymbolEvidenceIds_t    *identities;
    TbSymbolEvidenceBudgets_t budgets;
    TbSymbolEvidenceLimits_t  limits;
    TbSymbolEvidenceFact_t   *retired;
    size_t                    facts;
    size_t                    builds;
};

struct tb_symbol_evidence_fact {
    TbSymbolEvidence_t      *owner;
    TbSymbolArtifactLease_t *lease;
    TbSymbolEvidencePlan_t   plan;
    TbSymbolEvidenceClaim_t *claims;
    TbSymbolEvidenceFact_t **dependencies;
    TbSymbolEvidenceFact_t  *next;
    size_t                   claim_count;
    size_t                   dependency_count;
    size_t                   capacity;
    size_t                   allocation;
    size_t                   references;
    bool                     withdrawn;
    bool                     published;
};

struct tb_symbol_evidence_build {
    TbSymbolEvidence_t       *owner;
    TbSymbolEvidenceFact_t   *candidate;
    TbSymbolEvidenceRequest_t request;
    TbSymbolEvidenceFact_t  **direct;
    size_t                    direct_count;
    size_t                    claim_cursor;
    size_t                    dependency_cursor;
    size_t                    ancestor_cursor;
    size_t                    comparison;
    TbSymbolEvidenceFact_t   *adding;
    size_t                    allocation;
    TbSymbolOutcome_e         outcome;
};

static bool valid_accounts(TbSymbolEvidenceBudgets_t budgets)
{
    const TbSymbolBudget_t *accounts[] = {budgets.evidence, budgets.construction};
    for (size_t i = 0; i < 2; ++i) {
        const TbSymbolBudget_t *at = accounts[i];
        while (at && at != budgets.frontend)
            at = at->parent;
        if (!at)
            return false;
    }

    return true;
}


static void *allocate(TbSymbolBudget_t *account, size_t bytes)
{
    if (!tb_symbol_budget_reserve(account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(account, bytes);

    return result;
}


TbSymbolEvidence_t *tb_symbol_evidence_create(TbSymbolArtifacts_t *artifacts,
    TbSymbolEvidenceIds_t *identities, TbSymbolEvidenceBudgets_t budgets, TbSymbolEvidenceLimits_t limits)
{
    if (!artifacts || !identities || !budgets.frontend || !budgets.evidence || !budgets.construction ||
        !valid_accounts(budgets) ||
        !limits.facts || !limits.builds || !limits.claims || !limits.dependencies) {
        return NULL;
    }

    TbSymbolEvidence_t *owner = allocate(budgets.frontend, sizeof(*owner));
    if (!owner)
        return NULL;

    owner->artifacts  = artifacts;
    owner->identities = identities;
    owner->budgets    = budgets;
    owner->limits     = limits;

    return owner;
}


bool tb_symbol_evidence_destroy(TbSymbolEvidence_t *owner)
{
    if (!owner)
        return true;
    if (owner->facts || owner->builds)
        return false;

    TbSymbolBudget_t *account = owner->budgets.frontend;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(*owner));

    return true;
}


static bool same_work(TbSymbolWorkIdentity_t left, TbSymbolWorkIdentity_t right)
{
    return left.request == right.request && left.consumer == right.consumer &&
           left.revision == right.revision && left.generation == right.generation;
}


bool tb_symbol_evidence_retain(TbSymbolEvidenceFact_t *fact)
{
    if (!fact || !fact->published || !fact->references || fact->references == SIZE_MAX)
        return false;

    ++fact->references;

    return true;
}


void tb_symbol_evidence_release(TbSymbolEvidenceFact_t *fact)
{
    if (!fact || !fact->references)
        return;

    --fact->references;
    if (fact->references)
        return;

    fact->next           = fact->owner->retired;
    fact->owner->retired = fact;
}


static bool locally_current(const TbSymbolEvidenceFact_t *fact)
{
    return fact && fact->published && fact->references && !fact->withdrawn &&
           tb_symbol_artifact_lease_content_current(fact->lease);
}


bool tb_symbol_evidence_current(const TbSymbolEvidenceFact_t *fact)
{
    if (!locally_current(fact))
        return false;

    for (size_t i = 0; i < fact->dependency_count; ++i) {
        if (!locally_current(fact->dependencies[i]))
            return false;
    }

    return true;
}


bool tb_symbol_evidence_withdraw(TbSymbolEvidenceFact_t *fact)
{
    if (!fact || !fact->published || !fact->references || fact->withdrawn)
        return false;

    fact->withdrawn = true;

    return true;
}


bool tb_symbol_evidence_view(const TbSymbolEvidenceFact_t *fact, TbSymbolEvidencePlan_t *plan,
    const TbSymbolEvidenceClaim_t **claims, size_t *count)
{
    if (!plan || !claims || !count || !tb_symbol_evidence_current(fact))
        return false;

    *plan   = fact->plan;
    *claims = fact->claims;
    *count  = fact->claim_count;

    return true;
}


static bool valid_claim(TbSymbolEvidenceClaim_t claim, uint64_t content)
{
    if (claim.kind < TB_SYMBOL_CLAIM_ELF_DIRECTORY || claim.kind > TB_SYMBOL_CLAIM_DISCOVERY_INVENTORY ||
        claim.coverage < TB_SYMBOL_CLAIM_COMPLETE || claim.coverage > TB_SYMBOL_CLAIM_UNSUPPORTED ||
        claim.offset > claim.section_bytes || claim.length > claim.section_bytes - claim.offset) {
        return false;
    }
    if (claim.record.kind == TB_SYMBOL_RECORD_INVALID) {
        return !claim.record.content_id && !claim.record.section_index &&
               !claim.record.unit_offset && !claim.record.record_offset;
    }

    return tb_symbol_record_valid(&claim.record) && claim.record.content_id == content &&
           claim.record.section_index == claim.section && claim.record.record_offset < claim.section_bytes;
}


void tb_symbol_evidence_discard(TbSymbolEvidenceBuild_t *build)
{
    if (!build)
        return;

    TbSymbolEvidence_t *owner = build->owner;
    for (size_t i = 0; i < build->direct_count; ++i)
        tb_symbol_evidence_release(build->direct[i]);

    if (build->candidate)
        tb_symbol_evidence_release(build->candidate);

    size_t allocation = build->allocation;
    free(build);
    --owner->builds;
    (void)tb_symbol_budget_release(owner->budgets.construction, allocation);
}


TbSymbolOutcome_e tb_symbol_evidence_begin(TbSymbolEvidence_t *owner, TbSymbolEvidenceRequest_t request,
    TbSymbolEvidencePlan_t *plan, TbSymbolEvidenceBuild_t **result)
{
    if (!owner || !plan || !result || !request.context || !request.request.request ||
        !request.request.consumer || !request.request.revision || !request.request.generation ||
        !request.process_generation || !request.claim_count || !request.claims ||
        (request.dependency_count && !request.dependencies)) {
        return TB_SYMBOL_MALFORMED;
    }
    if (owner->facts == owner->limits.facts || owner->builds == owner->limits.builds ||
        owner->identities->sequence == UINT64_MAX || request.claim_count > owner->limits.claims ||
        request.dependency_count > owner->limits.dependencies ||
        request.claim_count > (SIZE_MAX - sizeof(TbSymbolEvidenceFact_t)) / sizeof(*request.claims) ||
        request.dependency_count > (SIZE_MAX - sizeof(TbSymbolEvidenceBuild_t)) / sizeof(void *)) {
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    TbSymbolArtifactInfo_t info;
    if (!tb_symbol_artifact_info(owner->artifacts, request.context, &info) ||
        info.state != TB_SYMBOL_ARTIFACT_RETAINED) {
        return TB_SYMBOL_STALE;
    }

    size_t capacity = 0;
    for (size_t i = 0; i < request.dependency_count; ++i) {
        TbSymbolEvidenceFact_t *dependency = request.dependencies[i];
        if (!dependency || dependency->owner != owner || !tb_symbol_evidence_current(dependency))
            return TB_SYMBOL_STALE;

        size_t remaining = owner->limits.dependencies - capacity;
        if (dependency->dependency_count >= remaining)
            capacity = owner->limits.dependencies;
        else
            capacity += dependency->dependency_count + 1;
    }

    size_t bytes = sizeof(TbSymbolEvidenceFact_t) + request.claim_count * sizeof(*request.claims);
    if (capacity > (SIZE_MAX - bytes) / sizeof(void *))
        return TB_SYMBOL_RESOURCE_FAILURE;

    bytes += capacity * sizeof(void *);
    size_t temporary = sizeof(TbSymbolEvidenceBuild_t) + request.dependency_count * sizeof(void *);
    TbSymbolEvidenceBuild_t *build = allocate(owner->budgets.construction, temporary);
    if (!build)
        return TB_SYMBOL_RESOURCE_FAILURE;

    build->owner      = owner;
    build->request    = request;
    build->allocation = temporary;
    build->outcome    = TB_SYMBOL_PENDING;
    ++owner->builds;
    if (request.dependency_count)
        build->direct = (TbSymbolEvidenceFact_t **)(build + 1);

    TbSymbolEvidenceFact_t *fact = allocate(owner->budgets.evidence, bytes);
    if (!fact) {
        tb_symbol_evidence_discard(build);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    fact->owner         = owner;
    fact->allocation    = bytes;
    fact->references    = 1;
    fact->capacity      = capacity;
    fact->plan.identity = ++owner->identities->sequence;
    fact->claims        = (TbSymbolEvidenceClaim_t *)(fact + 1);
    fact->dependencies  = (TbSymbolEvidenceFact_t **)(fact->claims + request.claim_count);

    ++owner->facts;
    build->candidate = fact;

    fact->lease = tb_symbol_artifact_lease(owner->artifacts, request.context);
    if (!fact->lease) {
        tb_symbol_evidence_discard(build);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    fact->plan.request            = request.request;
    fact->plan.process_generation = request.process_generation;
    (void)tb_symbol_artifact_lease_capture(fact->lease, &fact->plan.capture);
    for (size_t i = 0; i < request.dependency_count; ++i) {
        if (!tb_symbol_evidence_retain(request.dependencies[i])) {
            tb_symbol_evidence_discard(build);
            return TB_SYMBOL_RESOURCE_FAILURE;
        }
        build->direct[build->direct_count++] = request.dependencies[i];
    }

    *plan   = fact->plan;
    *result = build;

    return TB_SYMBOL_SUCCESS;
}


static void dependency_step(TbSymbolEvidenceBuild_t *build)
{
    TbSymbolEvidenceFact_t *fact = build->candidate;
    if (build->adding) {
        if (build->comparison < fact->dependency_count) {
            if (fact->dependencies[build->comparison++] == build->adding)
                build->adding = NULL;
            return;
        }
        if (fact->dependency_count == fact->capacity || !tb_symbol_evidence_retain(build->adding)) {
            build->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }

        fact->dependencies[fact->dependency_count++] = build->adding;
        build->adding = NULL;
        return;
    }

    TbSymbolEvidenceFact_t *direct = build->direct[build->dependency_cursor];
    if (build->ancestor_cursor > direct->dependency_count) {
        ++build->dependency_cursor;
        build->ancestor_cursor = 0;
        return;
    }

    build->adding = build->ancestor_cursor ? direct->dependencies[build->ancestor_cursor - 1] : direct;
    ++build->ancestor_cursor;
    build->comparison = 0;
    if (!locally_current(build->adding))
        build->outcome = TB_SYMBOL_STALE;
}


TbSymbolOutcome_e tb_symbol_evidence_step(TbSymbolEvidenceBuild_t *build, unsigned steps)
{
    if (!build || !steps || steps > 256)
        return TB_SYMBOL_MALFORMED;
    if (build->outcome != TB_SYMBOL_PENDING)
        return build->outcome;

    for (unsigned i = 0; i < steps && build->outcome == TB_SYMBOL_PENDING; ++i) {
        TbSymbolEvidenceFact_t *fact = build->candidate;
        if (!tb_symbol_artifact_lease_current(fact->lease)) {
            build->outcome = TB_SYMBOL_STALE;
        } else if (build->claim_cursor < build->request.claim_count) {
            TbSymbolEvidenceClaim_t claim = build->request.claims[build->claim_cursor];
            if (!valid_claim(claim, fact->plan.capture.content)) {
                build->outcome = TB_SYMBOL_MALFORMED;
            } else {
                fact->claims[build->claim_cursor++] = claim;
                ++fact->claim_count;
            }
        } else if (build->dependency_cursor < build->direct_count) {
            dependency_step(build);
        } else {
            build->outcome = TB_SYMBOL_SUCCESS;
        }
    }

    return build->outcome;
}


void tb_symbol_evidence_cancel(TbSymbolEvidenceBuild_t *build)
{
    if (build)
        build->outcome = TB_SYMBOL_CANCELLED;
}


TbSymbolOutcome_e tb_symbol_evidence_finish(TbSymbolEvidenceBuild_t *build,
    TbSymbolEvidencePlan_t completion, TbSymbolOutcome_e outcome,
    TbSymbolEvidenceFact_t **result)
{
    if (!build || !result || outcome <= TB_SYMBOL_PENDING || outcome > TB_SYMBOL_OPERATIONAL_FAILURE)
        return TB_SYMBOL_MALFORMED;
    const TbSymbolEvidencePlan_t *plan = &build->candidate->plan;
    TbSymbolArtifactCapture_t left = plan->capture;
    TbSymbolArtifactCapture_t right = completion.capture;
    if (!same_work(plan->request, completion.request) ||
        plan->process_generation != completion.process_generation || plan->identity != completion.identity ||
        left.context != right.context || left.revision != right.revision || left.content != right.content ||
        left.content_revision != right.content_revision || left.slot != right.slot ||
        left.backing.bytes != right.backing.bytes || left.backing.key.device != right.backing.key.device ||
        left.backing.key.inode != right.backing.key.inode) {
        return TB_SYMBOL_STALE;
    }

    TbSymbolEvidenceFact_t *fact = build->candidate;
    if (outcome == TB_SYMBOL_SUCCESS) {
        outcome = build->outcome == TB_SYMBOL_PENDING ? TB_SYMBOL_MALFORMED : build->outcome;
        if (outcome == TB_SYMBOL_SUCCESS && !tb_symbol_artifact_lease_current(fact->lease))
            outcome = TB_SYMBOL_STALE;

        for (size_t i = 0; outcome == TB_SYMBOL_SUCCESS && i < fact->dependency_count; ++i) {
            if (!locally_current(fact->dependencies[i]))
                outcome = TB_SYMBOL_STALE;
        }
    }
    if (outcome == TB_SYMBOL_SUCCESS) {
        fact->published  = true;
        build->candidate = NULL;
        *result          = fact;
    }

    tb_symbol_evidence_discard(build);

    return outcome;
}


bool tb_symbol_evidence_collect(TbSymbolEvidence_t *owner)
{
    if (!owner || !owner->retired)
        return false;

    TbSymbolEvidenceFact_t *fact = owner->retired;
    if (fact->dependency_count) {
        tb_symbol_evidence_release(fact->dependencies[--fact->dependency_count]);
        return true;
    }

    owner->retired = fact->next;
    tb_symbol_artifact_lease_release(fact->lease);
    size_t allocation = fact->allocation;
    free(fact);
    --owner->facts;
    (void)tb_symbol_budget_release(owner->budgets.evidence, allocation);

    return true;
}
