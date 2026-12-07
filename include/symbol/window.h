#ifndef THE_BUGGER_SYMBOL_WINDOW_H
#define THE_BUGGER_SYMBOL_WINDOW_H

#include "symbol/search.h"

enum {
    TB_SYMBOL_WINDOW_ROWS          = 256,
    TB_SYMBOL_WINDOW_SUMMARY_BYTES = 256,
    TB_SYMBOL_WINDOW_BYTES         = 1024 * 1024,
    TB_SYMBOL_WINDOW_HEADER_BYTES  = 160,
    TB_SYMBOL_WINDOW_ROW_BYTES     = 128
};

typedef struct tb_symbol_window TbSymbolWindow_t;

typedef struct {
    TbSymbolMatchText_t text;
    uint64_t            original_bytes;
    bool                available;
    bool                truncated;
} TbSymbolWindowText_t;

typedef struct {
    TbSymbolWorkIdentity_t    query;
    TbSymbolArtifactCapture_t capture;
    TbSymbolCompanionOrigin_e origin;
    uint64_t                  total;
    uint64_t                  begin;
    uint64_t                  end;
} TbSymbolWindowCursor_t;

typedef struct {
    TbSymbolWindowCursor_t cursor;
    TbSymbolWindowText_t   origin_path;
} TbSymbolWindowView_t;

typedef struct {
    TbSymbolRecordId_t    identity;
    TbSymbolEntityKind_e  kind;
    TbSymbolEntityRole_e  role;
    uint64_t              line;
    uint64_t              column;
    unsigned              matched_fields;
    bool                  has_line;
    bool                  has_column;
    bool                  source_incomplete;
    bool                  source_ambiguous;
    uint32_t              source_count;
    TbSymbolWindowText_t  fields[TB_SYMBOL_INDEX_FIELDS];
} TbSymbolWindowRow_t;

/* Complete single-inventory plans only. Borrow search/index/patterns unchanged
 * until completion or destruction. Query identity is nonzero, caller-assigned
 * and never reused in its identity domain; it is not a helper process identity.
 * Begin is a multiple of 256 below total, or zero for an empty plan. Canonical
 * intervals have 256 rows except the final interval; pressure never shrinks one.
 * Every eligible index shape fits this bounded schema, including missing and
 * arbitrarily long fields. Summaries are display text, never actionable arguments.
 * Required account owns bookkeeping, offsets and exact payload, including failed
 * candidates until destroy. Old/candidate/IPC ownership must all stay charged. */
TbSymbolWindow_t *tb_symbol_window_build(const TbSymbolSearch_t *search, TbSymbolWorkIdentity_t query,
    uint64_t begin, TbSymbolBudget_t *account);
/* Internal combined-window composition: singleton totals are local to this
 * envelope, never a whole-query completeness claim. Ordinal selects one exact
 * match from a complete search. The combined owner supplies global intervals. */
TbSymbolWindow_t *tb_symbol_window_build_singleton(const TbSymbolSearch_t *search,
    TbSymbolWorkIdentity_t query, size_t ordinal, TbSymbolBudget_t *account);
/* Validate one complete singleton without allocation. Views borrow payload;
 * framing/shape only, never scope truth, ordering or publication eligibility. */
bool tb_symbol_window_singleton(const void *payload, size_t bytes, TbSymbolWindowView_t *view,
    TbSymbolWindowRow_t *row);
/* Private version-2 display payload; explicit big-endian integers, no pointers
 * or C ABI. Borrows a complete immutable input frame through completion/discard.
 * Validates framing, canonical intervals, field/ID shape and within-window ID
 * uniqueness, not the truth/order/completeness of native metadata. The enclosing
 * owner must check expected query, exact scope, revisions, generations, coverage
 * and dependency evidence before atomic publication. No descriptor or authority
 * is carried. Completed windows own all their bytes independently of this input.
 * Unknown versions fail UNSUPPORTED; malformed known frames expose no prefix. */
TbSymbolWindow_t *tb_symbol_window_decode(const void *payload, size_t bytes, TbSymbolBudget_t *account);
/* One bounded header/row/allocation action, at most 1280 copied/inspected text
 * bytes and at most 128 identity comparisons. Cancellation/deadlines belong to
 * the outer job. No filesystem, helper submission, debugger operation or publication. */
TbSymbolOutcome_e tb_symbol_window_step(TbSymbolWindow_t *window);
bool tb_symbol_window_ready(const TbSymbolWindow_t *window);
/* SUCCESS only; immutable borrowed views through destroy. Explicit byte lengths
 * preserve NUL/non-ASCII bytes. Renderers must escape rather than treat as C text.
 * Historical eligibility and evidence withdrawal remain separate owner state. */
bool tb_symbol_window_view(const TbSymbolWindow_t *window, TbSymbolWindowView_t *view);
bool tb_symbol_window_row(const TbSymbolWindow_t *window, size_t index, TbSymbolWindowRow_t *row);
bool tb_symbol_window_payload(const TbSymbolWindow_t *window, TbSymbolMatchText_t *payload);
/* Same captured identity/total, exact adjacent interval. False at either end,
 * preserving output. A cursor is a navigation claim, never current evidence;
 * reopening or changed inventory must not reactivate it. */
bool tb_symbol_window_adjacent(const TbSymbolWindow_t *window, bool next, TbSymbolWindowCursor_t *cursor);
bool tb_symbol_window_cancel(TbSymbolWindow_t *window);
uint64_t tb_symbol_window_progress(const TbSymbolWindow_t *window);
void tb_symbol_window_destroy(TbSymbolWindow_t *window);

#endif // THE_BUGGER_SYMBOL_WINDOW_H
