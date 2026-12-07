#include "symbol/results.h"
#include "discovery_internal.h"

#include <stdlib.h>
#include <string.h>

static const unsigned char drop_magic[] = {0x54, 0x42, 0x44, 0x44};

typedef struct {
    TbSymbolMatchText_t            input;
    unsigned char                 *recipe;
    size_t                         bytes;
    TbSymbolCompanionScopeMember_t scope;
    uint64_t                       handle;
    uint64_t                       generation;
    unsigned char                  receipt[TB_SYMBOL_DISCOVERY_RECEIPT_BYTES];
    bool                           evidenced;
} ResultMember_t;

typedef struct {
    TbSymbolQueryScope_t      *scope;
    ResultMember_t            *members;
    const TbSymbolMatchText_t *inputs;
    TbSymbolDiscoveryWindow_t  query;
    unsigned char             *query_bytes;
    size_t                     query_length;
    size_t                     count;
    size_t                     references;
    size_t                     allocation;
    size_t                     recipe_charge;
    size_t                     cursor;
    size_t                     copied;
    bool                       prepared;
    bool                       established;
    bool                       invalid;
    TbSymbolMergedView_t       established_view;
} ResultPlan_t;

typedef enum {
    RESULT_PREPARE,
    RESULT_DROP,
    RESULT_BUILD,
    RESULT_IMPORT,
    RESULT_QUERY,
    RESULT_DECODE,
    RESULT_CHECK,
    RESULT_PUBLISH
} ResultPhase_e;

typedef struct result_candidate {
    ResultPlan_t            *plan;
    TbSymbolMerged_t        *window;
    TbSymbolEvidenceBuild_t *evidence;
    TbSymbolEvidencePlan_t   evidence_plan;
    TbSymbolEvidenceClaim_t  claim;
    TbSymbolWorkIdentity_t   work;
    uint64_t                 process;
    uint64_t                 begin;
    size_t                   cursor;
    size_t                   row;
    size_t                   compared;
    unsigned char           *arguments;
    size_t                   argument_bytes;
    unsigned char           *reply;
    size_t                   reply_bytes;
    size_t                   copied;
    const unsigned char     *borrowed;
    unsigned char            receipt[TB_SYMBOL_DISCOVERY_RECEIPT_BYTES];
    TbSymbolOutcome_e        outcome;
    TbSymbolOutcome_e        completion;
    uint32_t                 detail;
    bool                     admitted;
    bool                     received;
    bool                     worker_completed;
    bool                     released;
    bool                     cancel_sent;
    bool                     rebuilding;
    bool                     cleanup_drop;
    bool                     retiring;
    bool                     historical;
    bool                     hidden;
    ResultPhase_e            phase;
} ResultCandidate_t;

struct tb_symbol_results {
    TbSymbolResultsConfig_t config;
    ResultCandidate_t      *pending;
    ResultCandidate_t      *published;
    ResultCandidate_t      *retired;
    TbSymbolOutcome_e       last;
};

static bool same_work(TbSymbolWorkIdentity_t a, TbSymbolWorkIdentity_t b)
{
    return a.request == b.request && a.consumer == b.consumer && a.revision == b.revision &&
           a.generation == b.generation;
}


static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.revision == b.revision && a.content == b.content &&
           a.content_revision == b.content_revision && a.slot == b.slot &&
           a.backing.bytes == b.backing.bytes && a.backing.key.device == b.backing.key.device &&
           a.backing.key.inode == b.backing.key.inode;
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


static bool descendant(TbSymbolBudget_t *child, const TbSymbolBudget_t *root)
{
    for (unsigned i = 0; child && i < 4; ++i, child = child->parent) {
        if (child == root)
            return true;
    }

    return false;
}


TbSymbolResults_t *tb_symbol_results_create(TbSymbolResultsConfig_t config)
{
    if (!config.helper || !config.artifacts || !config.evidence || !config.frontend || !config.construction ||
        !config.identities || !config.consumer || !config.limits.members || !config.limits.recipe_bytes ||
        !descendant(config.construction, config.frontend) || config.construction == config.frontend ||
        config.limits.members > (SIZE_MAX - sizeof(ResultPlan_t)) / sizeof(ResultMember_t)) {
        return NULL;
    }

    TbSymbolResults_t *owner = allocate(config.frontend, sizeof(*owner));
    if (owner)
        owner->config = config;

    return owner;
}


static ResultCandidate_t *candidate(TbSymbolResults_t *owner, ResultPlan_t *plan)
{
    ResultCandidate_t *result = allocate(owner->config.frontend, sizeof(*result));
    if (!result)
        return NULL;

    result->plan  = plan;
    result->phase = RESULT_PREPARE;

    return result;
}


TbSymbolOutcome_e tb_symbol_results_commit(TbSymbolResults_t *owner, TbSymbolQueryScope_t *scope,
                                           const TbSymbolMatchText_t *recipes,
                                           TbSymbolDiscoveryWindow_t  query)
{
    size_t                 count;
    TbSymbolWorkIdentity_t identity;
    if (!owner || !scope || !tb_symbol_query_scope_count(scope, &count) ||
        !tb_symbol_query_scope_request(scope, &identity) || !same_work(identity, query.query) ||
        identity.consumer != owner->config.consumer || (count && !recipes)) {
        return TB_SYMBOL_MALFORMED;
    }
    if (!tb_symbol_query_scope_current(scope))
        return TB_SYMBOL_STALE;
    if (owner->retired || count > owner->config.limits.members)
        return TB_SYMBOL_RESOURCE_FAILURE;

    query.handle             = 1;
    query.process_generation = 1;
    query.begin              = 0;
    size_t query_bytes       = tb_symbol_discovery_window_size(query);
    if (!query_bytes || query_bytes > owner->config.limits.recipe_bytes)
        return TB_SYMBOL_MALFORMED;
    size_t        bytes = sizeof(ResultPlan_t) + count * sizeof(ResultMember_t);
    ResultPlan_t *plan  = allocate(owner->config.frontend, bytes);
    if (!plan)
        return TB_SYMBOL_RESOURCE_FAILURE;
    ResultCandidate_t *next = candidate(owner, plan);
    if (!next) {
        free(plan);
        (void)tb_symbol_budget_release(owner->config.frontend, bytes);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    plan->members      = (ResultMember_t *)(plan + 1);
    plan->allocation   = bytes;
    plan->scope        = scope;
    plan->inputs       = recipes;
    plan->query        = query;
    plan->query_length = query_bytes;
    plan->count        = count;
    plan->references   = 1;
    if (owner->pending) {
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
        owner->pending->cursor  = 0;
        owner->retired          = owner->pending;
    }
    owner->pending = next;
    owner->last    = TB_SYMBOL_PENDING;

    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_results_prepared(const TbSymbolResults_t *owner)
{
    return owner && (!owner->pending || owner->pending->plan->prepared);
}


TbSymbolOutcome_e tb_symbol_results_navigate(TbSymbolResults_t *owner, uint64_t begin, bool rebuild)
{
    if (!owner || !owner->published || owner->published->hidden || owner->published->historical)
        return TB_SYMBOL_STALE;
    if (owner->pending || owner->retired)
        return TB_SYMBOL_RESOURCE_FAILURE;

    ResultPlan_t *plan = owner->published->plan;
    if (!plan || plan->invalid || !tb_symbol_query_scope_evidenced(plan->scope))
        return TB_SYMBOL_STALE;
    if (begin % TB_SYMBOL_WINDOW_ROWS ||
        (plan->established_view.total ? begin >= plan->established_view.total : begin != 0)) {
        return TB_SYMBOL_MALFORMED;
    }
    if (plan->references == SIZE_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    ResultCandidate_t *next = candidate(owner, plan);
    if (!next)
        return TB_SYMBOL_RESOURCE_FAILURE;

    ++plan->references;
    next->phase      = rebuild ? RESULT_DROP : RESULT_QUERY;
    next->rebuilding = rebuild;
    next->begin      = begin;
    owner->pending   = next;
    owner->last      = TB_SYMBOL_PENDING;

    return TB_SYMBOL_SUCCESS;
}


void tb_symbol_results_cancel(TbSymbolResults_t *owner)
{
    if (owner && owner->pending)
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
}


static bool visible(const ResultCandidate_t *result)
{
    return result && !result->hidden && result->window &&
           (result->historical ||
            (result->plan && !result->plan->invalid && tb_symbol_query_scope_evidenced(result->plan->scope)));
}


bool tb_symbol_results_close(TbSymbolResults_t *owner)
{
    if (!owner)
        return false;

    tb_symbol_results_cancel(owner);
    if (!visible(owner->published))
        return false;
    owner->published->historical = true;
    owner->published->cursor     = 0;

    return true;
}


void tb_symbol_results_close_context(TbSymbolResults_t *owner, uint64_t context)
{
    if (!owner || !context)
        return;

    if (owner->pending && tb_symbol_query_scope_contains(owner->pending->plan->scope, context))
        owner->pending->outcome = TB_SYMBOL_CANCELLED;
    if (owner->published && owner->published->plan &&
        tb_symbol_query_scope_contains(owner->published->plan->scope, context)) {
        if (visible(owner->published))
            owner->published->historical = true;
        else
            owner->published->hidden = true;
        owner->published->cursor = 0;
    }
}


void tb_symbol_results_withdraw(TbSymbolResults_t *owner)
{
    if (!owner)
        return;

    tb_symbol_results_cancel(owner);
    if (owner->published)
        owner->published->hidden = true;
}


static ResultCandidate_t *find(TbSymbolResults_t *owner, TbSymbolWorkIdentity_t identity)
{
    if (!owner)
        return NULL;
    ResultCandidate_t *items[] = {owner->pending, owner->retired, owner->published};
    for (unsigned i = 0; i < 3; ++i) {
        if (items[i] && items[i]->admitted && same_work(items[i]->work, identity))
            return items[i];
    }

    return NULL;
}


bool tb_symbol_results_receive(TbSymbolResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                               TbSymbolHelperResult_t result)
{
    if (!identity)
        return false;
    ResultCandidate_t *next = find(owner, *identity);
    if (!next)
        return false;
    if (next->received)
        return true;

    if (result.descriptor >= 0 || result.length > TB_SYMBOL_WINDOW_BYTES) {
        next->completion = TB_SYMBOL_MALFORMED;
        next->received   = true;
        return true;
    }
    next->detail           = result.detail;
    next->worker_completed = result.worker_completed;
    if (result.outcome != TB_SYMBOL_SUCCESS || next->outcome != TB_SYMBOL_PENDING || next->retiring) {
        next->completion = result.outcome;
        next->received   = true;
        return true;
    }
    if (next->phase == RESULT_BUILD) {
        if (result.length != sizeof(next->receipt))
            next->completion = TB_SYMBOL_MALFORMED;
        else {
            memcpy(next->receipt, result.payload, sizeof(next->receipt));
            next->completion = TB_SYMBOL_SUCCESS;
        }
        next->received = true;
        return true;
    }
    if (next->phase == RESULT_DROP) {
        next->completion = result.length ? TB_SYMBOL_MALFORMED : TB_SYMBOL_SUCCESS;
        next->received   = true;
        return true;
    }
    if (!next->reply) {
        if (!result.length) {
            next->completion = TB_SYMBOL_MALFORMED;
            next->received   = true;
            return true;
        }
        next->reply = allocate(owner->config.construction, result.length);
        if (!next->reply) {
            next->completion = TB_SYMBOL_RESOURCE_FAILURE;
            next->received   = true;
            return true;
        }
        next->reply_bytes = result.length;
        next->borrowed    = result.payload;
        return false;
    }
    if (next->copied != next->reply_bytes)
        return false;

    next->borrowed   = NULL;
    next->completion = TB_SYMBOL_SUCCESS;
    next->received   = true;

    return true;
}


bool tb_symbol_results_released(TbSymbolResults_t *owner, const TbSymbolWorkIdentity_t *identity,
                                uint64_t process_generation)
{
    if (!identity)
        return false;
    ResultCandidate_t *next = find(owner, *identity);
    if (!next || !next->received || process_generation != next->process)
        return false;

    next->released = true;

    return true;
}


static TbSymbolOutcome_e submit(TbSymbolResults_t *owner, ResultCandidate_t *next, uint32_t operation,
                                const void *arguments, size_t bytes)
{
    if (next->admitted)
        return TB_SYMBOL_PENDING;
    if (tb_symbol_helper_state(owner->config.helper) != TB_SYMBOL_HELPER_READY)
        return TB_SYMBOL_OPERATIONAL_FAILURE;
    if (owner->config.identities->request == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolWorkIdentity_t identity = next->plan->query.query;
    identity.request                = ++owner->config.identities->request;
    TbSymbolAdmission_e admission   = tb_symbol_helper_submit(
        owner->config.helper,
        &(TbSymbolHelperRequest_t) {
            .identity  = identity,
            .operation = operation,
            .priority  = operation == TB_SYMBOL_OPERATION_DISCOVERY_BUILD ?
                TB_SYMBOL_CONSTRUCTION : TB_SYMBOL_INTERACTIVE,
            .heavy     = operation != TB_SYMBOL_OPERATION_DISCOVERY_DROP,
            .arguments = arguments,
            .length    = bytes
        });
    if (admission != TB_SYMBOL_ADMITTED)
        return admission == TB_SYMBOL_BUSY || admission == TB_SYMBOL_NO_RESOURCE
                   ? TB_SYMBOL_RESOURCE_FAILURE
                   : TB_SYMBOL_OPERATIONAL_FAILURE;

    next->work             = identity;
    next->process          = tb_symbol_helper_process_generation(owner->config.helper);
    next->admitted         = true;
    next->received         = false;
    next->released         = false;
    next->cancel_sent      = false;
    next->completion       = TB_SYMBOL_PENDING;
    next->worker_completed = false;
    next->detail           = 0;
    next->copied           = 0;

    return TB_SYMBOL_PENDING;
}


static void clear_job(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    if (next->arguments) {
        free(next->arguments);
        (void)tb_symbol_budget_release(owner->config.construction, next->argument_bytes);
        next->arguments      = NULL;
        next->argument_bytes = 0;
    }
    next->admitted    = false;
    next->received    = false;
    next->released    = false;
    next->cancel_sent = false;
}


static void prepare(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    ResultPlan_t *plan = next->plan;
    if (plan->cursor == plan->count) {
        if (!plan->query_bytes) {
            plan->query_bytes = allocate(owner->config.frontend, plan->query_length);
            if (!plan->query_bytes) {
                next->outcome = TB_SYMBOL_RESOURCE_FAILURE;
                return;
            }
            plan->recipe_charge += plan->query_length;
        }
        /* Pattern encoding only copies its two counted text spans. Bound the
         * total here; large patterns are copied through the same incremental
         * path below before the small header is encoded. */
        const TbSymbolMatchText_t fields[] = {
            plan->query.name.text,
            plan->query.path.text
        };
        size_t                    total    = fields[0].bytes + fields[1].bytes;
        if (plan->copied < total) {
            size_t field  = plan->copied >= fields[0].bytes ? 1 : 0;
            size_t offset = field ? plan->copied - fields[0].bytes : plan->copied;
            size_t bytes  = fields[field].bytes - offset;
            if (bytes > 2048)
                bytes = 2048;
            memcpy(plan->query_bytes + TB_SYMBOL_DISCOVERY_WINDOW_BYTES + plan->copied,
                   fields[field].data + offset, bytes);
            plan->copied += bytes;
            return;
        }
        TbSymbolDiscoveryWindow_t header = plan->query;
        header.name.text                 = (TbSymbolMatchText_t) {0};
        header.path.text                 = (TbSymbolMatchText_t) {0};
        if (!tb_symbol_discovery_window_encode(header, plan->query_bytes, TB_SYMBOL_DISCOVERY_WINDOW_BYTES)) {
            next->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        tb_symbol_protocol_put(plan->query_bytes + 92, plan->query.name.text.bytes, 4);
        tb_symbol_protocol_put(plan->query_bytes + 96, plan->query.path.text.bytes, 4);
        plan->query.name.text.data =
            plan->query.name.text.bytes ? plan->query_bytes + TB_SYMBOL_DISCOVERY_WINDOW_BYTES : NULL;
        plan->query.path.text.data =
            plan->query.path.text.bytes
                ? plan->query_bytes + TB_SYMBOL_DISCOVERY_WINDOW_BYTES + plan->query.name.text.bytes
                : NULL;
        plan->prepared = true;
        plan->inputs   = NULL;
        next->phase    = RESULT_BUILD;
        return;
    }

    ResultMember_t *member = &plan->members[plan->cursor];
    if (!member->recipe) {
        TbSymbolMatchText_t input = plan->inputs[plan->cursor];
        if (!input.data || input.bytes < TB_SYMBOL_DISCOVERY_BUILD_BYTES ||
            input.bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES ||
            plan->recipe_charge > owner->config.limits.recipe_bytes ||
            input.bytes > owner->config.limits.recipe_bytes - plan->recipe_charge ||
            plan->query_length > owner->config.limits.recipe_bytes - plan->recipe_charge - input.bytes) {
            next->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        member->recipe = allocate(owner->config.frontend, input.bytes);
        if (!member->recipe) {
            next->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        member->bytes        = input.bytes;
        member->input        = input;
        plan->recipe_charge += input.bytes;
        (void)tb_symbol_query_scope_member(plan->scope, plan->cursor, &member->scope);
        return;
    }
    if (plan->copied < member->bytes) {
        size_t bytes = member->bytes - plan->copied;
        if (bytes > 2048)
            bytes = 2048;
        memcpy(member->recipe + plan->copied, member->input.data + plan->copied, bytes);
        plan->copied += bytes;
        return;
    }

    TbSymbolDiscoveryBuild_t request;
    TbSymbolOutcome_e outcome = tb_symbol_discovery_build_header(member->recipe, member->bytes, &request);
    if (outcome != TB_SYMBOL_SUCCESS)
        next->outcome = outcome;
    else if (!same_capture(request.capture, member->scope.capture) || request.origin != member->scope.origin)
        next->outcome = TB_SYMBOL_STALE;
    else {
        member->input = (TbSymbolMatchText_t) {0};
        ++plan->cursor;
        plan->copied = 0;
    }
}


static void drop_step(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    ResultPlan_t *plan = next->plan;
    if (next->cursor == plan->count) {
        next->cursor = 0;
        next->phase  = RESULT_BUILD;
        return;
    }
    ResultMember_t *member  = &plan->members[next->cursor];
    uint64_t        process = tb_symbol_helper_process_generation(owner->config.helper);
    if (!member->handle || member->generation != process ||
        tb_symbol_helper_reaped_generation(owner->config.helper) >= member->generation) {
        member->handle = 0;
        ++next->cursor;
        return;
    }
    if (!next->admitted) {
        unsigned char arguments[24];
        memcpy(arguments, drop_magic, sizeof(drop_magic));
        tb_symbol_protocol_put(arguments + 4, 1, 4);
        tb_symbol_protocol_put(arguments + 8, member->generation, 8);
        tb_symbol_protocol_put(arguments + 16, member->handle, 8);
        TbSymbolOutcome_e outcome =
            submit(owner, next, TB_SYMBOL_OPERATION_DISCOVERY_DROP, arguments, sizeof(arguments));
        if (outcome != TB_SYMBOL_PENDING)
            next->outcome = outcome;
        return;
    }
    if (!next->released)
        return;

    TbSymbolOutcome_e outcome = next->completion;
    clear_job(owner, next);
    if (outcome != TB_SYMBOL_SUCCESS && outcome != TB_SYMBOL_STALE) {
        next->outcome = outcome;
        return;
    }
    member->handle = 0;
    ++next->cursor;
}


static void build_step(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    ResultPlan_t *plan = next->plan;
    if (next->cursor == plan->count) {
        next->cursor = 0;
        next->phase  = RESULT_QUERY;
        return;
    }
    ResultMember_t *member = &plan->members[next->cursor];
    if (!next->admitted) {
        if (owner->config.identities->handle == UINT64_MAX) {
            next->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        if (!member->handle) {
            member->handle     = ++owner->config.identities->handle;
            member->generation = tb_symbol_helper_process_generation(owner->config.helper);
            tb_symbol_protocol_put(member->recipe + 8, member->handle, 8);
        }
        TbSymbolOutcome_e outcome =
            submit(owner, next, TB_SYMBOL_OPERATION_DISCOVERY_BUILD, member->recipe, member->bytes);
        if (outcome != TB_SYMBOL_PENDING)
            next->outcome = outcome;
        return;
    }
    if (!next->released)
        return;
    if (next->completion != TB_SYMBOL_SUCCESS) {
        next->outcome = next->completion;

        /* A broken frame can also report Malformed. Only a completed native
         * failure establishes bad metadata; a prior diagnostic alone does not. */
        bool native_failure = next->worker_completed &&
            (next->detail & TB_SYMBOL_DETAIL_DISCOVERY) != 0;
        if (native_failure && next->rebuilding && next->completion == TB_SYMBOL_MALFORMED)
            plan->invalid = true;

        /* Reader-integrity failures invalidate every dependent inventory for
         * this frozen content. Ordinary resource/cancellation failures do not. */
        if (native_failure &&
            (next->detail & UINT32_C(0xf00)) == ((uint32_t)TB_SYMBOL_FILE_CHANGED << 8U))
            (void)tb_symbol_artifact_withdraw(owner->config.artifacts, member->scope.capture.content);

        clear_job(owner, next);
        return;
    }

    TbSymbolDiscoveryReceipt_t receipt;
    TbSymbolDiscoveryBuild_t   request;
    if (!tb_symbol_discovery_receipt_decode(next->receipt, sizeof(next->receipt), &receipt) ||
        tb_symbol_discovery_build_header(member->recipe, member->bytes, &request) != TB_SYMBOL_SUCCESS ||
        !same_capture(receipt.capture, member->scope.capture) || receipt.origin != member->scope.origin ||
        receipt.handle != member->handle || receipt.process_generation != next->process ||
        receipt.provenance != request.provenance) {
        next->outcome = TB_SYMBOL_MALFORMED;
        clear_job(owner, next);
        return;
    }
    if (member->evidenced) {
        /* Handle and worker generation are disposable. All captured identity,
         * coverage, record-count and reserved bytes must reproduce exactly. */
        unsigned char prior[TB_SYMBOL_DISCOVERY_RECEIPT_BYTES];
        memcpy(prior, member->receipt, sizeof(prior));
        tb_symbol_protocol_put(prior + 8, receipt.handle, 8);
        tb_symbol_protocol_put(prior + 344, receipt.process_generation, 8);
        if (memcmp(prior, next->receipt, sizeof(prior)) != 0) {
            plan->invalid = true;
            next->outcome = TB_SYMBOL_MALFORMED;
        }
        clear_job(owner, next);
        ++next->cursor;
        return;
    }
    memcpy(member->receipt, next->receipt, sizeof(member->receipt));
    bool partial = receipt.provenance == TB_SYMBOL_SEARCH_DWARF ?
        receipt.dwarf.unsupported_records || receipt.dwarf.partial_names || receipt.dwarf.partial_sources ||
        receipt.dwarf.sources.unsupported_scopes || receipt.dwarf.sources.unsupported_units :
        receipt.elf.unsupported_tables || receipt.elf.unsupported_entries;
    TbSymbolEvidenceCoverage_e coverage = receipt.records ? TB_SYMBOL_CLAIM_COMPLETE :
        TB_SYMBOL_CLAIM_ABSENT;
    if (partial)
        coverage = TB_SYMBOL_CLAIM_PARTIAL;
    bool unsupported = receipt.provenance == TB_SYMBOL_SEARCH_DWARF ?
        !receipt.dwarf.sources.available_units &&
            (receipt.dwarf.sources.unsupported_scopes || receipt.dwarf.sources.unsupported_units) :
        !receipt.elf.validated_tables && receipt.elf.unsupported_tables;
    if (unsupported && !receipt.records)
        coverage = TB_SYMBOL_CLAIM_UNSUPPORTED;

    /* This nonreused query identity names the exact retained inventory recipe,
     * not every inventory sharing its DWARF/ELF provenance category. */
    next->claim = (TbSymbolEvidenceClaim_t) {
        .kind     = TB_SYMBOL_CLAIM_DISCOVERY_INVENTORY,
        .coverage = coverage,
        .selector = plan->query.query.request
    };
    TbSymbolOutcome_e outcome =
        tb_symbol_evidence_begin(owner->config.evidence,
                                 (TbSymbolEvidenceRequest_t) {
                                     .context            = receipt.capture.context,
                                     .request            = next->work,
                                     .process_generation = next->process,
                                     .claims             = &next->claim,
                                     .claim_count        = 1
                                 },
                                 &next->evidence_plan, &next->evidence);
    clear_job(owner, next);
    if (outcome != TB_SYMBOL_SUCCESS)
        next->outcome = outcome;
    else
        next->phase = RESULT_IMPORT;
}


static void import_step(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    TbSymbolOutcome_e outcome = tb_symbol_evidence_step(next->evidence, 256);
    if (outcome == TB_SYMBOL_PENDING)
        return;

    TbSymbolEvidenceFact_t *fact = NULL;
    outcome        = tb_symbol_evidence_finish(next->evidence, next->evidence_plan, outcome, &fact);
    next->evidence = NULL;
    if (outcome == TB_SYMBOL_SUCCESS) {
        outcome = tb_symbol_query_scope_bind(next->plan->scope, next->cursor, fact);
        tb_symbol_evidence_release(fact);
    }
    if (outcome != TB_SYMBOL_SUCCESS)
        next->outcome = outcome;
    else {
        next->plan->members[next->cursor++].evidenced = true;
        next->phase                                   = RESULT_BUILD;
    }
    (void)owner;
}


static void query_step(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    ResultPlan_t *plan = next->plan;
    if (!next->admitted) {
        uint64_t process = tb_symbol_helper_process_generation(owner->config.helper);
        if (!next->arguments && next->cursor < plan->count) {
            ResultMember_t *member = &plan->members[next->cursor++];
            if (!member->handle || member->generation != process)
                next->outcome = TB_SYMBOL_STALE;
            return;
        }
        if (!next->arguments) {
            size_t ceiling = TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES;
            if (plan->query_length > ceiling - 16 || plan->count > (ceiling - 16 - plan->query_length) / 8) {
                next->outcome = TB_SYMBOL_RESOURCE_FAILURE;
                return;
            }
            next->argument_bytes = 16 + plan->query_length + plan->count * 8;
            next->arguments      = allocate(owner->config.construction, next->argument_bytes);
            if (!next->arguments) {
                next->argument_bytes = 0;
                next->outcome        = TB_SYMBOL_RESOURCE_FAILURE;
                return;
            }
            tb_symbol_protocol_put(next->arguments, plan->query_length, 8);
            tb_symbol_protocol_put(next->arguments + 8, plan->count, 8);
            next->copied = 0;
            next->row    = 0;
            return;
        }
        if (next->copied < plan->query_length) {
            size_t bytes = plan->query_length - next->copied;
            if (bytes > 2048)
                bytes = 2048;
            memcpy(next->arguments + 16 + next->copied, plan->query_bytes + next->copied, bytes);
            next->copied += bytes;
            return;
        }
        if (next->row < plan->count) {
            tb_symbol_protocol_put(next->arguments + 16 + plan->query_length + next->row * 8,
                                   plan->members[next->row].handle, 8);
            ++next->row;
            return;
        }
        tb_symbol_protocol_put(next->arguments + 16 + 16, process, 8);
        tb_symbol_protocol_put(next->arguments + 16 + 56, next->begin, 8);
        TbSymbolOutcome_e outcome =
            submit(owner, next, TB_SYMBOL_OPERATION_DISCOVERY_MERGED, next->arguments, next->argument_bytes);
        if (outcome != TB_SYMBOL_PENDING)
            next->outcome = outcome;
        return;
    }
    if (!next->released)
        return;

    TbSymbolOutcome_e outcome = next->completion;
    clear_job(owner, next);
    if (outcome != TB_SYMBOL_SUCCESS) {
        next->outcome = outcome;
        return;
    }
    next->row = 0;
    if (next->reply_bytes < 104 ||
        next->reply_bytes >
            104 + TB_SYMBOL_WINDOW_ROWS * (16 + TB_SYMBOL_WINDOW_HEADER_BYTES + TB_SYMBOL_WINDOW_ROW_BYTES +
                                           (TB_SYMBOL_INDEX_FIELDS + 1) * TB_SYMBOL_WINDOW_SUMMARY_BYTES)) {
        next->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    next->window = tb_symbol_merged_decode(next->reply, next->reply_bytes, owner->config.frontend);
    if (!next->window)
        next->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    else
        next->phase = RESULT_DECODE;
}


static void check_step(TbSymbolResults_t *owner, ResultCandidate_t *next)
{
    TbSymbolMergedView_t view;
    if (!tb_symbol_merged_view(next->window, &view) || !same_work(view.query, next->plan->query.query) ||
        view.begin != next->begin) {
        next->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    ResultPlan_t *plan = next->plan;
    if (plan->established &&
        (view.total != plan->established_view.total ||
         memcmp(view.sequence, plan->established_view.sequence, sizeof(view.sequence)) != 0)) {
        plan->invalid = true;
        next->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (next->row == view.end - view.begin) {
        ResultCandidate_t   *old = owner->published;
        TbSymbolMergedView_t prior;
        if (old && old->plan == plan && tb_symbol_merged_view(old->window, &prior) &&
            prior.begin == view.begin) {
            TbSymbolMatchText_t a;
            TbSymbolMatchText_t b;
            if (!tb_symbol_merged_payload(old->window, &a) || !tb_symbol_merged_payload(next->window, &b) ||
                a.bytes != b.bytes) {
                plan->invalid = true;
                next->outcome = TB_SYMBOL_MALFORMED;
                return;
            }
            if (next->compared < a.bytes) {
                size_t bytes = a.bytes - next->compared;
                if (bytes > 1024)
                    bytes = 1024;
                if (memcmp(a.data + next->compared, b.data + next->compared, bytes) != 0) {
                    plan->invalid = true;
                    next->outcome = TB_SYMBOL_MALFORMED;
                }
                next->compared += bytes;
                return;
            }
        }
        next->phase = RESULT_PUBLISH;
        return;
    }

    size_t               member;
    TbSymbolWindowView_t scope;
    TbSymbolWindowRow_t  row;
    if (!tb_symbol_merged_row(next->window, next->row++, &member, &scope, &row) || member >= plan->count ||
        !same_capture(scope.cursor.capture, plan->members[member].scope.capture) ||
        scope.cursor.origin != plan->members[member].scope.origin) {
        next->outcome = TB_SYMBOL_MALFORMED;
    }
}


static bool retire(TbSymbolResults_t *owner, ResultCandidate_t *next, bool keep_window)
{
    if (!next)
        return true;
    next->retiring = true;
    if (next->admitted) {
        if (next->cleanup_drop) {
            if (!next->released)
                return false;
            if (next->completion == TB_SYMBOL_SUCCESS || next->completion == TB_SYMBOL_STALE)
                next->plan->members[next->cursor].handle = 0;
            clear_job(owner, next);
            next->cleanup_drop = false;
            return false;
        }
        if (!next->received && !next->cancel_sent) {
            (void)tb_symbol_helper_cancel(owner->config.helper, next->work);
            next->cancel_sent = true;
        }
        if (!next->released)
            return false;
        clear_job(owner, next);
        return false;
    }
    if (next->evidence) {
        tb_symbol_evidence_discard(next->evidence);
        next->evidence = NULL;
        return false;
    }
    if (next->window && !keep_window) {
        if (tb_symbol_merged_discard(next->window))
            next->window = NULL;
        return false;
    }
    if (next->reply) {
        free(next->reply);
        (void)tb_symbol_budget_release(owner->config.construction, next->reply_bytes);
        next->reply = NULL;
        return false;
    }
    if (next->arguments) {
        clear_job(owner, next);
        return false;
    }
    ResultPlan_t *plan = next->plan;
    if (plan) {
        if (plan->references > 1) {
            --plan->references;
            next->plan = NULL;
            return false;
        }
        if (next->cursor < plan->count) {
            next->phase            = RESULT_DROP;
            ResultMember_t *member = &plan->members[next->cursor];
            if (member->handle) {
                uint64_t process = tb_symbol_helper_process_generation(owner->config.helper);
                if (member->generation != process ||
                    tb_symbol_helper_reaped_generation(owner->config.helper) >= member->generation) {
                    member->handle = 0;
                    return false;
                }
                unsigned char arguments[24];
                memcpy(arguments, drop_magic, sizeof(drop_magic));
                tb_symbol_protocol_put(arguments + 4, 1, 4);
                tb_symbol_protocol_put(arguments + 8, member->generation, 8);
                tb_symbol_protocol_put(arguments + 16, member->handle, 8);
                (void)submit(owner, next, TB_SYMBOL_OPERATION_DISCOVERY_DROP, arguments, sizeof(arguments));
                next->cleanup_drop = next->admitted;
                return false;
            }
            if (member->recipe) {
                free(member->recipe);
                (void)tb_symbol_budget_release(owner->config.frontend, member->bytes);
                plan->recipe_charge -= member->bytes;
                member->recipe       = NULL;
                return false;
            }
            ++next->cursor;
            return false;
        }
        if (plan->scope) {
            if (tb_symbol_query_scope_discard(plan->scope))
                plan->scope = NULL;
            return false;
        }
        free(plan->query_bytes);
        (void)tb_symbol_budget_release(owner->config.frontend, plan->recipe_charge);
        size_t bytes = plan->allocation;
        free(plan);
        (void)tb_symbol_budget_release(owner->config.frontend, bytes);
        next->plan = NULL;
        return false;
    }
    if (keep_window)
        return true;

    free(next);
    (void)tb_symbol_budget_release(owner->config.frontend, sizeof(*next));

    return true;
}


TbSymbolOutcome_e tb_symbol_results_step(TbSymbolResults_t *owner)
{
    if (!owner)
        return TB_SYMBOL_MALFORMED;
    if (owner->retired) {
        if (retire(owner, owner->retired, false))
            owner->retired = NULL;
        return TB_SYMBOL_PENDING;
    }
    ResultCandidate_t *next = owner->pending;
    if (!next) {
        if (owner->published && (owner->published->historical || owner->published->hidden))
            (void)retire(owner, owner->published, true);
        return owner->last;
    }
    if (next->outcome == TB_SYMBOL_PENDING &&
        (next->plan->invalid || !tb_symbol_query_scope_current(next->plan->scope)))
        next->outcome = TB_SYMBOL_STALE;
    if (next->outcome != TB_SYMBOL_PENDING) {
        owner->last    = next->outcome;
        owner->pending = NULL;
        owner->retired = next;
        next->cursor   = 0;
        return TB_SYMBOL_PENDING;
    }
    if (next->borrowed) {
        size_t bytes = next->reply_bytes - next->copied;
        if (bytes > 2048)
            bytes = 2048;
        memcpy(next->reply + next->copied, next->borrowed + next->copied, bytes);
        next->copied += bytes;
        return TB_SYMBOL_PENDING;
    }

    switch (next->phase) {
    case RESULT_PREPARE:
        prepare(owner, next);
        break;
    case RESULT_DROP:
        drop_step(owner, next);
        break;
    case RESULT_BUILD:
        build_step(owner, next);
        break;
    case RESULT_IMPORT:
        import_step(owner, next);
        break;
    case RESULT_QUERY:
        query_step(owner, next);
        break;
    case RESULT_DECODE: {
        TbSymbolOutcome_e outcome = tb_symbol_merged_step(next->window);
        if (outcome == TB_SYMBOL_SUCCESS) {
            free(next->reply);
            (void)tb_symbol_budget_release(owner->config.construction, next->reply_bytes);
            next->reply = NULL;
            next->phase = RESULT_CHECK;
        } else if (outcome != TB_SYMBOL_PENDING) {
            next->outcome = outcome;
        }
        break;
    }
    case RESULT_CHECK:
        check_step(owner, next);
        break;
    case RESULT_PUBLISH:
        if (next->plan->invalid || !tb_symbol_query_scope_evidenced(next->plan->scope)) {
            next->outcome = TB_SYMBOL_STALE;
            break;
        }
        (void)tb_symbol_merged_view(next->window, &next->plan->established_view);
        next->plan->established = true;
        owner->retired          = owner->published;
        if (owner->retired)
            owner->retired->cursor = 0;
        owner->published = next;
        owner->pending   = NULL;
        owner->last      = TB_SYMBOL_SUCCESS;
        break;
    }

    return owner->pending || owner->retired ? TB_SYMBOL_PENDING : owner->last;
}


bool tb_symbol_results_view(const TbSymbolResults_t *owner, TbSymbolMergedView_t *view, bool *historical)
{
    if (!owner || !view || !historical || !visible(owner->published))
        return false;

    *historical = owner->published->historical;

    return tb_symbol_merged_view(owner->published->window, view);
}


bool tb_symbol_results_row(const TbSymbolResults_t *owner, size_t ordinal, size_t *member,
                           TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row)
{
    return owner && visible(owner->published) &&
           tb_symbol_merged_row(owner->published->window, ordinal, member, scope, row);
}


bool tb_symbol_results_coverage(const TbSymbolResults_t *owner, size_t member,
                                TbSymbolDiscoveryReceipt_t *receipt)
{
    return owner && visible(owner->published) && owner->published->plan &&
           member < owner->published->plan->count &&
           tb_symbol_discovery_receipt_decode(owner->published->plan->members[member].receipt,
                                              TB_SYMBOL_DISCOVERY_RECEIPT_BYTES, receipt);
}


bool tb_symbol_results_destroy(TbSymbolResults_t *owner)
{
    if (!owner)
        return true;
    if (owner->pending || owner->retired)
        return false;
    if (owner->published) {
        if (!owner->published->retiring)
            owner->published->cursor = 0;
        owner->published->hidden = true;
        if (!retire(owner, owner->published, false))
            return false;
        owner->published = NULL;
    }

    TbSymbolBudget_t *account = owner->config.frontend;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(*owner));

    return true;
}
