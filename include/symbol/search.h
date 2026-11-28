#ifndef THE_BUGGER_SYMBOL_SEARCH_H
#define THE_BUGGER_SYMBOL_SEARCH_H

#include "symbol/index.h"

typedef struct tb_symbol_search TbSymbolSearch_t;

enum {
    TB_SYMBOL_SEARCH_FUNCTION     = 1,
    TB_SYMBOL_SEARCH_DATA         = 2,
    TB_SYMBOL_SEARCH_DEFINITION   = 1,
    TB_SYMBOL_SEARCH_DECLARATION  = 2,
    TB_SYMBOL_SEARCH_DWARF        = 1,
    TB_SYMBOL_SEARCH_SYMTAB       = 2,
    TB_SYMBOL_SEARCH_DYNSYM       = 4,
    TB_SYMBOL_SEARCH_PRIMARY      = 1,
    TB_SYMBOL_SEARCH_COMPANION    = 2,
    TB_SYMBOL_SEARCH_NAME         = 1,
    TB_SYMBOL_SEARCH_QUALIFIED    = 2,
    TB_SYMBOL_SEARCH_LINKAGE      = 4
};

typedef struct {
    const TbSymbolPattern_t *name;
    const TbSymbolPattern_t *source_path;
    unsigned                kinds;
    unsigned                roles;
    unsigned                provenance;
    unsigned                origins;
} TbSymbolSearchRequest_t;

typedef struct {
    size_t   ordinal;
    unsigned matched_fields;
} TbSymbolSearchHit_t;

/* Functions and nonlocal-data inventory, definitions, DWARF, either origin.
 * Name remains required: even an empty browse must be explicitly compiled.
 * NULL source_path disables that filter; an active empty path pattern still
 * requires an available recorded path. Path patterns use their own mode/folding.
 * An explicit zero mask selects nothing, not a fallback default. */
void tb_symbol_search_defaults(TbSymbolSearchRequest_t *request);
/* Borrow one complete index and ready patterns unchanged until destruction.
 * Own a complete worst-case match plan under the required account, including
 * unused capacity; all source/index allocations have their separate owners.
 * No filesystem, helper scheduling, debugger activity or frontend publication.
 * A later scope owner must validate all dependencies before accepting results. */
TbSymbolSearch_t *tb_symbol_search_create(const TbSymbolIndex_t *index,
    TbSymbolSearchRequest_t request, TbSymbolBudget_t *account);
/* 1..256 bounded metadata/byte/fallback actions. Filters precede collecting
 * matches. No row/window ceiling on total matches and no prefix result access.
 * Empty name pattern browses unnamed records too. Invalid calls preserve state. */
TbSymbolOutcome_e tb_symbol_search_step(TbSymbolSearch_t *search, unsigned max_steps);
bool tb_symbol_search_ready(const TbSymbolSearch_t *search);
size_t tb_symbol_search_count(const TbSymbolSearch_t *search);
bool tb_symbol_search_hit(const TbSymbolSearch_t *search, size_t ordinal, TbSymbolSearchHit_t *hit);
/* Complete plan only. Resolve through this query's own index, never an index
 * supplied by a different request. Returned text borrows that unchanged index;
 * these getters do not extend its lifetime or validate enclosing scope evidence. */
bool tb_symbol_search_record(const TbSymbolSearch_t *search, size_t ordinal,
    TbSymbolIndexRecord_t *record, unsigned *matched_fields);
bool tb_symbol_search_scope(const TbSymbolSearch_t *search, TbSymbolArtifactCapture_t *capture,
    TbSymbolCompanionOrigin_e *origin, TbSymbolMatchText_t *origin_path);
/* Irreversible cancellation, with no published prefix. Allocation ownership
 * remains until destroy; cancelling a completed plan is rejected. */
bool tb_symbol_search_cancel(TbSymbolSearch_t *search);
uint64_t tb_symbol_search_progress(const TbSymbolSearch_t *search);
void tb_symbol_search_destroy(TbSymbolSearch_t *search);

#endif // THE_BUGGER_SYMBOL_SEARCH_H
