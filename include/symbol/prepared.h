#ifndef THE_BUGGER_SYMBOL_PREPARED_H
#define THE_BUGGER_SYMBOL_PREPARED_H

#include "symbol/evidence.h"
#include "symbol/scalar.h"

enum { TB_SYMBOL_PREPARED_LIMIT = 8 * 1024 * 1024 };

typedef struct tb_symbol_prepared      TbSymbolPrepared_t;
typedef struct tb_symbol_prepared_fact TbSymbolPreparedFact_t;

typedef enum {
    TB_SYMBOL_PREPARE_SOURCE,
    TB_SYMBOL_PREPARE_DISASSEMBLY,
    TB_SYMBOL_PREPARE_BREAKPOINT,
    TB_SYMBOL_PREPARE_WATCH,
    TB_SYMBOL_PREPARE_MEMORY
} TbSymbolPrepareAction_e;

typedef enum {
    TB_SYMBOL_PREPARE_RECORDED_SOURCE,
    TB_SYMBOL_PREPARE_CODE,
    TB_SYMBOL_PREPARE_DATA
} TbSymbolPrepareKind_e;

/* Producer-validated artifact coordinates, not relocated addresses. A zero
 * extent establishes a point only. It cannot establish a Watch read footprint.
 * Source path is complete, NUL-terminated and within the receiving path limit;
 * Source also retains its physical declaration owner and derivation identity;
 * no name, linkage spelling or GDB expression substitutes for record identity. */
typedef struct {
    TbSymbolRecordId_t    record;
    TbSymbolRecordId_t    source_record;
    TbSymbolPrepareKind_e kind;
    uint64_t              section;
    uint64_t              address;
    uint64_t              bytes;
    uint64_t              line;
    uint64_t              source_derivation;
    uint64_t              source_row;
    uint64_t              operation_index;
    const char           *path;
} TbSymbolPreparedLocation_t;

typedef struct {
    TbSymbolPreparedLocation_t location;
    TbSymbolPrepareAction_e    action;
    TbSymbolEvidenceFact_t    *support;
    const TbSymbolScalarSchema_t *scalar;
} TbSymbolPreparedRequest_t;

typedef struct {
    TbSymbolArtifactCapture_t  capture;
    TbSymbolPreparedLocation_t location;
    TbSymbolPrepareAction_e    action;
    uint64_t                   identity;
    const TbSymbolScalarSchema_t *scalar;
} TbSymbolPreparedView_t;

/* Frontend-owned immutable facts, independent of helper/cache generations.
 * prepared is a distinct descendant of frontend, capped at 8 MiB. Every owner,
 * fact, string and retained capacity is charged. Identities never reset while
 * facts survive; the owner refuses destruction until every fact is released. */
TbSymbolPrepared_t *tb_symbol_prepared_create(TbSymbolBudget_t *frontend, TbSymbolBudget_t *prepared,
                                              uint64_t *identities);
bool tb_symbol_prepared_destroy(TbSymbolPrepared_t *owner);
/* Copies complete action facts only after reserving old/candidate ownership and
 * retaining matching current scoped evidence. Relevant supporting metadata must
 * have been validated by the producer: Source requires SOURCE coverage; runtime
 * actions require LOCATION coverage with selector CODE or DATA. No operation,
 * runtime binding, authorization, file reopening or helper work is performed. */
TbSymbolOutcome_e tb_symbol_prepared_publish(TbSymbolPrepared_t *owner, TbSymbolPreparedRequest_t request,
                                             TbSymbolPreparedFact_t **fact);
/* Shared account for consumer-owned plans retaining this fact; no new budget
 * or access authority is created. The account outlives every retained fact. */
/* Derive only Memory intent from an already validated data selection. Shares
 * exact location evidence, grants no binding/access and performs no I/O. */
TbSymbolPreparedFact_t *tb_symbol_prepared_memory(TbSymbolPreparedFact_t *fact);
TbSymbolBudget_t *tb_symbol_prepared_account(const TbSymbolPreparedFact_t *fact);
bool tb_symbol_prepared_retain(TbSymbolPreparedFact_t *fact);
void tb_symbol_prepared_release(TbSymbolPreparedFact_t *fact);
bool tb_symbol_prepared_view(const TbSymbolPreparedFact_t *fact, TbSymbolPreparedView_t *view);
/* Borrow exact immutable supporting scopes, including selected address-table
 * dependencies. Requires current facts and retention through use. */
/* Independently retained current metadata support; no authority upgrade. */
TbSymbolEvidenceFact_t *tb_symbol_prepared_support(const TbSymbolPreparedFact_t *fact);
bool tb_symbol_prepared_claims(const TbSymbolPreparedFact_t *fact,
    const TbSymbolEvidenceClaim_t **claims, size_t *count);

#endif // THE_BUGGER_SYMBOL_PREPARED_H
