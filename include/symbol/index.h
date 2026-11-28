#ifndef THE_BUGGER_SYMBOL_INDEX_H
#define THE_BUGGER_SYMBOL_INDEX_H

#include "symbol/companion.h"
#include "symbol/entities.h"
#include "symbol/identity.h"
#include "symbol/match.h"

typedef struct tb_symbol_index TbSymbolIndex_t;

typedef enum {
    TB_SYMBOL_INDEX_NAME,
    TB_SYMBOL_INDEX_QUALIFIED,
    TB_SYMBOL_INDEX_LINKAGE,
    TB_SYMBOL_INDEX_SOURCE_PATH,
    TB_SYMBOL_INDEX_FIELDS
} TbSymbolIndexField_e;

typedef struct {
    TbSymbolMatchText_t text;
    bool                available;
} TbSymbolIndexText_t;

typedef struct {
    TbSymbolRecordId_t   identity;
    TbSymbolEntityKind_e kind;
    TbSymbolEntityRole_e role;
    uint64_t             line;
    uint64_t             column;
    bool                 has_line;
    bool                 has_column;
    TbSymbolIndexText_t  fields[TB_SYMBOL_INDEX_FIELDS];
} TbSymbolIndexRecord_t;

typedef struct {
    TbSymbolArtifactCapture_t     capture;
    TbSymbolCompanionOrigin_e     origin;
    TbSymbolMatchText_t           origin_path;
    const TbSymbolIndexRecord_t  *records;
    size_t                       count;
    size_t                       record_limit;
} TbSymbolIndexRequest_t;

/* Reconstructible helper metadata, not independent frontend validation evidence.
 * Provider supplies one complete, uniquely enumerated physical inventory and
 * complete validated byte fields. Its source/dependency evidence stays borrowed
 * unchanged through construction; this core does not decode metadata or infer
 * artifact-wide completeness from that inventory. Missing fields remain absent.
 * Producers establish eligible roles/locality separately; DATA is not proof of
 * nonlocality or storage. Captured scope/source proof must be rechecked by the
 * enclosing operation.
 *
 * All owned state/records/order/text use index_account. The required account
 * and explicit positive record_limit have no production defaults before SE10.
 * Allocate actual inventory size, never the configured ceiling. Constructor
 * performs no I/O, copying or sorting. */
TbSymbolIndex_t *tb_symbol_index_create(TbSymbolIndexRequest_t request, TbSymbolBudget_t *index_account);
/* One bounded metadata/copy/heap/comparison action. max_bytes is 64..65536;
 * comparisons inspect at most that combined allowance across both operands.
 * No qsort, recursion, source reopen or locale. Complete physical-ID sorting
 * rejects duplicates before display sorting; different names cannot hide them.
 * Outer job owns cancellation, deadlines and captured-generation checks. */
TbSymbolOutcome_e tb_symbol_index_step(TbSymbolIndex_t *index, size_t max_bytes);
bool tb_symbol_index_ready(const TbSymbolIndex_t *index);
size_t tb_symbol_index_count(const TbSymbolIndex_t *index);
/* SUCCESS only, immutable borrowed fields through destroy. Order: available
 * qualified/name/linkage fallback, source path, available line/column, kind, exact
 * physical identity. Missing fields sort last; strings compare unsigned bytes.
 * These are display/discovery facts, never Source/runtime/action authority. */
bool tb_symbol_index_record(const TbSymbolIndex_t *index, size_t ordinal, TbSymbolIndexRecord_t *record);
bool tb_symbol_index_scope(const TbSymbolIndex_t *index, TbSymbolArtifactCapture_t *capture,
    TbSymbolCompanionOrigin_e *origin, TbSymbolMatchText_t *origin_path);
uint64_t tb_symbol_index_progress(const TbSymbolIndex_t *index);
void tb_symbol_index_destroy(TbSymbolIndex_t *index);

#endif // THE_BUGGER_SYMBOL_INDEX_H
