#ifndef THE_BUGGER_SYMBOL_MERGED_H
#define THE_BUGGER_SYMBOL_MERGED_H

#include "symbol/window.h"
#include "symbol/sha256.h"

typedef struct tb_symbol_merged TbSymbolMerged_t;

typedef struct {
    const TbSymbolIndex_t *const *indexes;
    size_t                        count;
    TbSymbolSearchRequest_t       search;
    TbSymbolWorkIdentity_t        query;
    uint64_t                      begin;
} TbSymbolMergedRequest_t;

typedef struct {
    TbSymbolWorkIdentity_t query;
    uint64_t               total;
    uint64_t               begin;
    uint64_t               end;
    unsigned char          sequence[TB_SHA256_DIGEST_BYTES];
} TbSymbolMergedView_t;

/* Complete captured member order, including empty inventories. Borrow indexes,
 * pointer array and ready patterns unchanged through discard. Full-field merge
 * uses index order, with captured member ordinal breaking exact physical ties.
 * One search per member; no partial scope or summary sorting. */
TbSymbolMerged_t *tb_symbol_merged_build(TbSymbolMergedRequest_t request, TbSymbolBudget_t *account);
/* Private version-1 combined envelope: 104-byte header, then counted singleton
 * windows with exact member ordinals. Immutable bytes are borrowed through step.
 * A complete owned window (bookkeeping included) cannot exceed 1 MiB. */
TbSymbolMerged_t *tb_symbol_merged_decode(const void *payload, size_t bytes, TbSymbolBudget_t *account);
/* One bounded merge/comparison/hash/window/copy action, <=2048 text bytes.
 * Full ordered physical sequence is hashed before any window is exposed. The
 * witness detects reconstruction differences; it establishes no source identity
 * or metadata truth. Frozen captures, recipes and validation remain required. */
TbSymbolOutcome_e tb_symbol_merged_step(TbSymbolMerged_t *merged);
bool tb_symbol_merged_view(const TbSymbolMerged_t *merged, TbSymbolMergedView_t *view);
bool tb_symbol_merged_row(const TbSymbolMerged_t *merged, size_t ordinal, size_t *member,
                          TbSymbolWindowView_t *scope, TbSymbolWindowRow_t *row);
bool tb_symbol_merged_payload(const TbSymbolMerged_t *merged, TbSymbolMatchText_t *payload);
uint64_t tb_symbol_merged_progress(const TbSymbolMerged_t *merged);
/* One child/owned group per call, retaining charges until true. */
bool tb_symbol_merged_discard(TbSymbolMerged_t *merged);

#endif // THE_BUGGER_SYMBOL_MERGED_H
