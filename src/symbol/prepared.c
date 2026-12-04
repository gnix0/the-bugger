#include "symbol/prepared.h"

#include <stdlib.h>
#include <string.h>

struct tb_symbol_prepared {
    TbSymbolBudget_t *account;
    uint64_t         *identities;
    size_t            facts;
};

struct tb_symbol_prepared_fact {
    TbSymbolPrepared_t     *owner;
    TbSymbolEvidenceFact_t *support;
    TbSymbolPreparedView_t  view;
    size_t                  references;
    size_t                  charge;
    TbSymbolScalarSchema_t  *scalar;
    _Alignas(TbSymbolScalarSchema_t) unsigned char data[];
};

static bool eligible(TbSymbolPreparedRequest_t request)
{
    TbSymbolPreparedLocation_t location = request.location;
    if (!tb_symbol_record_valid(&location.record) || request.action < TB_SYMBOL_PREPARE_SOURCE ||
        request.action > TB_SYMBOL_PREPARE_MEMORY || location.kind < TB_SYMBOL_PREPARE_RECORDED_SOURCE ||
        location.kind > TB_SYMBOL_PREPARE_DATA)
        return false;

    bool source = request.action == TB_SYMBOL_PREPARE_SOURCE;
    bool compiled = request.action == TB_SYMBOL_PREPARE_BREAKPOINT &&
                    location.kind == TB_SYMBOL_PREPARE_CODE && location.path;
    if (source || compiled)
        return (compiled || location.kind == TB_SYMBOL_PREPARE_RECORDED_SOURCE) &&
               location.path && location.line && location.line <= INT32_MAX &&
               tb_symbol_record_valid(&location.source_record) &&
               location.source_record.kind == TB_SYMBOL_RECORD_DIE &&
               location.source_record.content_id == location.record.content_id &&
               (!compiled || !location.operation_index);
    if (location.path || location.line || location.source_derivation || location.source_row ||
        location.operation_index || location.source_record.kind != TB_SYMBOL_RECORD_INVALID ||
        location.source_record.content_id || location.source_record.section_index ||
        location.source_record.unit_offset || location.source_record.record_offset ||
        location.kind == TB_SYMBOL_PREPARE_RECORDED_SOURCE)
        return false;
    if (request.action == TB_SYMBOL_PREPARE_DISASSEMBLY || request.action == TB_SYMBOL_PREPARE_BREAKPOINT)
        return location.kind == TB_SYMBOL_PREPARE_CODE;

    return location.kind == TB_SYMBOL_PREPARE_DATA;
}


TbSymbolPrepared_t *tb_symbol_prepared_create(TbSymbolBudget_t *frontend, TbSymbolBudget_t *prepared,
                                              uint64_t *identities)
{
    if (!frontend || !prepared || !identities || prepared == frontend ||
        prepared->limit > TB_SYMBOL_PREPARED_LIMIT)
        return NULL;

    TbSymbolBudget_t *parent = prepared;
    for (unsigned i = 0; parent && parent != frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != frontend || !tb_symbol_budget_reserve(prepared, sizeof(TbSymbolPrepared_t)))
        return NULL;

    TbSymbolPrepared_t *owner = calloc(1, sizeof(*owner));
    if (!owner) {
        (void)tb_symbol_budget_release(prepared, sizeof(*owner));
        return NULL;
    }
    owner->account    = prepared;
    owner->identities = identities;

    return owner;
}


bool tb_symbol_prepared_destroy(TbSymbolPrepared_t *owner)
{
    if (!owner)
        return true;
    if (owner->facts)
        return false;

    TbSymbolBudget_t *account = owner->account;
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolPrepared_t));

    return true;
}


TbSymbolOutcome_e tb_symbol_prepared_publish(TbSymbolPrepared_t *owner, TbSymbolPreparedRequest_t request,
                                             TbSymbolPreparedFact_t **fact)
{
    if (!owner || !fact || !eligible(request) ||
        (request.scalar && (request.action != TB_SYMBOL_PREPARE_WATCH ||
                            !tb_symbol_scalar_schema(request.scalar) ||
                            request.location.bytes != request.scalar->bytes)))
        return TB_SYMBOL_UNSUPPORTED;

    TbSymbolEvidencePlan_t         plan;
    const TbSymbolEvidenceClaim_t *claims;
    size_t                         count;
    if (!tb_symbol_evidence_view(request.support, &plan, &claims, &count))
        return TB_SYMBOL_STALE;
    if (plan.capture.content != request.location.record.content_id)
        return TB_SYMBOL_MALFORMED;

    bool supported = false;
    for (size_t i = 0; i < count; ++i) {
        if (claims[i].coverage != TB_SYMBOL_CLAIM_COMPLETE ||
            !tb_symbol_record_equal(&claims[i].record, &request.location.record))
            continue;
        if (request.action == TB_SYMBOL_PREPARE_SOURCE)
            supported = supported || claims[i].kind == TB_SYMBOL_CLAIM_DWARF_SOURCE;
        else
            supported = supported || (claims[i].kind == TB_SYMBOL_CLAIM_LOCATION &&
                                      claims[i].selector == (uint64_t)request.location.kind);
    }
    if (request.action == TB_SYMBOL_PREPARE_BREAKPOINT && request.location.path) {
        bool compiled = false;
        for (size_t i = 0; i < count; ++i) {
            compiled = compiled ||
                (claims[i].kind == TB_SYMBOL_CLAIM_COMPILED_LINE &&
                 claims[i].coverage == TB_SYMBOL_CLAIM_COMPLETE &&
                 tb_symbol_record_equal(&claims[i].record, &request.location.record) &&
                 claims[i].selector == request.location.source_row);
        }
        supported = supported && compiled;
    }
    if (request.scalar) {
        bool scalar_supported = false;
        for (size_t i = 0; i < count; ++i) {
            scalar_supported = scalar_supported ||
                (claims[i].kind == TB_SYMBOL_CLAIM_SCALAR &&
                 claims[i].coverage == TB_SYMBOL_CLAIM_COMPLETE &&
                 tb_symbol_record_equal(&claims[i].record, &request.location.record));
        }
        supported = supported && scalar_supported;
    }
    if (!supported)
        return TB_SYMBOL_UNSUPPORTED;

    size_t path_bytes = 0;
    if (request.location.path) {
        path_bytes = strnlen(request.location.path, 4096);
        if (!path_bytes || path_bytes >= 4096)
            return TB_SYMBOL_UNSUPPORTED;
        ++path_bytes;
    }
    size_t scalar_bytes = request.scalar ? sizeof(TbSymbolScalarSchema_t) : 0;
    if (path_bytes > SIZE_MAX - scalar_bytes)
        return TB_SYMBOL_RESOURCE_FAILURE;
    size_t extra = path_bytes + scalar_bytes;
    if (extra > SIZE_MAX - sizeof(TbSymbolPreparedFact_t) || owner->facts == SIZE_MAX ||
        *owner->identities == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    size_t charge = sizeof(TbSymbolPreparedFact_t) + extra;
    if (!tb_symbol_budget_reserve(owner->account, charge))
        return TB_SYMBOL_RESOURCE_FAILURE;

    TbSymbolPreparedFact_t *candidate = calloc(1, charge);
    if (candidate && request.scalar)
        candidate->scalar = (TbSymbolScalarSchema_t *)candidate->data;
    if (!candidate || !tb_symbol_evidence_retain(request.support)) {
        free(candidate);
        (void)tb_symbol_budget_release(owner->account, charge);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    candidate->owner      = owner;
    candidate->support    = request.support;
    candidate->references = 1;
    candidate->charge     = charge;
    candidate->view       = (TbSymbolPreparedView_t) {
        .capture  = plan.capture,
        .location = request.location,
        .action   = request.action,
        .identity = ++*owner->identities
    };
    if (request.scalar) {
        *candidate->scalar = *request.scalar;
        candidate->view.scalar = candidate->scalar;
    }
    if (path_bytes) {
        memcpy(candidate->data + scalar_bytes, request.location.path, path_bytes);
        candidate->view.location.path = (const char *)(candidate->data + scalar_bytes);
    }
    ++owner->facts;
    *fact = candidate;

    return TB_SYMBOL_SUCCESS;
}


TbSymbolBudget_t *tb_symbol_prepared_account(const TbSymbolPreparedFact_t *fact)
{
    return fact ? fact->owner->account : NULL;
}


bool tb_symbol_prepared_retain(TbSymbolPreparedFact_t *fact)
{
    if (!fact || fact->references == SIZE_MAX)
        return false;

    ++fact->references;
    return true;
}


void tb_symbol_prepared_release(TbSymbolPreparedFact_t *fact)
{
    if (!fact || --fact->references)
        return;

    TbSymbolPrepared_t *owner  = fact->owner;
    size_t              charge = fact->charge;
    tb_symbol_evidence_release(fact->support);
    free(fact);
    --owner->facts;
    (void)tb_symbol_budget_release(owner->account, charge);
}


bool tb_symbol_prepared_view(const TbSymbolPreparedFact_t *fact, TbSymbolPreparedView_t *view)
{
    if (!fact || !view || !tb_symbol_evidence_current(fact->support))
        return false;

    *view = fact->view;
    return true;
}


bool tb_symbol_prepared_claims(const TbSymbolPreparedFact_t *fact,
    const TbSymbolEvidenceClaim_t **claims, size_t *count)
{
    if (!fact)
        return false;

    TbSymbolEvidencePlan_t plan;
    return tb_symbol_evidence_view(fact->support, &plan, claims, count);
}


TbSymbolPreparedFact_t *tb_symbol_prepared_memory(TbSymbolPreparedFact_t *fact)
{
    TbSymbolPreparedView_t view;
    if (!tb_symbol_prepared_view(fact, &view) || view.location.kind != TB_SYMBOL_PREPARE_DATA ||
        (view.action != TB_SYMBOL_PREPARE_MEMORY && view.action != TB_SYMBOL_PREPARE_WATCH))
        return NULL;
    if (view.action == TB_SYMBOL_PREPARE_MEMORY)
        return tb_symbol_prepared_retain(fact) ? fact : NULL;

    TbSymbolPreparedFact_t *memory = NULL;
    if (tb_symbol_prepared_publish(fact->owner, (TbSymbolPreparedRequest_t) {
        .location = view.location,
        .action   = TB_SYMBOL_PREPARE_MEMORY,
        .support  = fact->support
    }, &memory) != TB_SYMBOL_SUCCESS)
        return NULL;

    return memory;
}


TbSymbolEvidenceFact_t *tb_symbol_prepared_support(const TbSymbolPreparedFact_t *fact)
{
    TbSymbolPreparedView_t view;
    if (!tb_symbol_prepared_view(fact, &view) || !tb_symbol_evidence_retain(fact->support))
        return NULL;
    return fact->support;
}
