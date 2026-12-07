#ifndef THE_BUGGER_SYMBOL_MATCH_H
#define THE_BUGGER_SYMBOL_MATCH_H

#include "symbol/schedule.h"

typedef struct tb_symbol_pattern TbSymbolPattern_t;

typedef enum {
    TB_SYMBOL_MATCH_EXACT,
    TB_SYMBOL_MATCH_PREFIX,
    TB_SYMBOL_MATCH_SUBSTRING
} TbSymbolMatchMode_e;

typedef struct {
    const unsigned char *data;
    size_t               bytes;
} TbSymbolMatchText_t;

typedef struct {
    TbSymbolMatchText_t text;
    TbSymbolMatchMode_e mode;
    bool               ascii_insensitive;
} TbSymbolPatternRequest_t;

/* Borrow request bytes unchanged until compilation completes or destruction.
 * Own complete folded bytes, substring prefix table and bookkeeping in account.
 * No default size limit: the required explicit account bounds every allocation.
 * Empty patterns are valid. No locale, Unicode normalization or I/O. */
TbSymbolPattern_t *tb_symbol_pattern_create(TbSymbolPatternRequest_t request, TbSymbolBudget_t *account);
/* 1..256 copy/compile actions, including individual substring fallback actions.
 * Invalid step arguments preserve state. No partial pattern is usable. */
TbSymbolOutcome_e tb_symbol_pattern_step(TbSymbolPattern_t *pattern, unsigned max_steps);
bool tb_symbol_pattern_ready(const TbSymbolPattern_t *pattern);
bool tb_symbol_pattern_empty(const TbSymbolPattern_t *pattern);
uint64_t tb_symbol_pattern_progress(const TbSymbolPattern_t *pattern);
void tb_symbol_pattern_destroy(TbSymbolPattern_t *pattern);

/* Caller-owned/accounted cursor; initialize before use and do not modify fields.
 * Borrow a completed unchanged pattern through
 * discard. extent is the complete raw field length, never its summary length.
 * Fields may contain NUL/non-ASCII bytes. No authority or text validity follows. */
typedef struct {
    const TbSymbolPattern_t *pattern;
    uint64_t                 extent;
    uint64_t                 seen;
    size_t                   matched;
    bool                     found;
    bool                     rejected;
    bool                     initialized;
} TbSymbolMatch_t;

bool tb_symbol_match_init(TbSymbolMatch_t *match, const TbSymbolPattern_t *pattern, uint64_t extent);
/* 1..256 byte/fallback actions. Reports consumed bytes, which can be zero while
 * making bounded fallback progress. Input cannot extend past captured extent;
 * invalid arguments preserve cursor and output. No early prefix success. */
TbSymbolOutcome_e tb_symbol_match_feed(TbSymbolMatch_t *match, TbSymbolMatchText_t input,
    unsigned max_steps, size_t *consumed);
/* Complete extent only, including for a known match/mismatch. Output untouched
 * before completion. Missing fields are handled separately by query selection. */
bool tb_symbol_match_result(const TbSymbolMatch_t *match, bool *matched);

#endif // THE_BUGGER_SYMBOL_MATCH_H
