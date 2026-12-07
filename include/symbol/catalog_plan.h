#ifndef THE_BUGGER_SYMBOL_CATALOG_PLAN_H
#define THE_BUGGER_SYMBOL_CATALOG_PLAN_H

#include "symbol/dwarf_semantics.h"

enum {
    TB_SYMBOL_CATALOG_PLAN_SCOPES          = 64,
    TB_SYMBOL_CATALOG_PLAN_HEADER          = 112,
    TB_SYMBOL_CATALOG_NAMES_UNEXAMINED     = 1,
    TB_SYMBOL_CATALOG_COMPRESSED           = 2,
    TB_SYMBOL_CATALOG_ROLE_CONFLICT        = 4,
    TB_SYMBOL_CATALOG_MISSING_ABBREVIATION = 8
};

typedef struct {
    uint64_t                       section_count;
    uint64_t                       object_type;
    uint64_t                       machine;
    uint64_t                       address_bytes;
    uint64_t                       byte_order;
    uint64_t                       string_section;
    uint64_t                       line_string_section;
    uint64_t                       offset_section;
    uint64_t                       line_section;
    unsigned                       limitations;
    TbSymbolSectionNames_e         names;
    size_t                         selection_count;
    size_t                         association_count;
    TbSymbolDwarfSourceSelection_t selections[TB_SYMBOL_CATALOG_PLAN_SCOPES];
    TbSymbolDwarfInfoAssociation_t associations[TB_SYMBOL_CATALOG_PLAN_SCOPES];
} TbSymbolCatalogRecipe_t;

typedef struct tb_symbol_catalog_plan TbSymbolCatalogPlan_t;

/* Helper-only section-role selection over a complete native directory and frozen
 * backing. Borrow both through destruction. Names select physical sections, not
 * semantic equivalence. Duplicate dependency roles remain unresolved; each INFO
 * scope binds to itself, and TYPES binds only when the INFO scope is unique.
 * No libelf, origin reopening, companion search, catalog indexing or target I/O.
 * The measured initial recipe profile admits at most 64 physical source scopes. */
TbSymbolCatalogPlan_t *tb_symbol_catalog_plan_create(TbSymbolSectionsView_t directory, int descriptor,
                                                     TbSymbolBudget_t *account);
/* One section, <=19 name bytes, reader action or scope association per call.
 * 64..65536-byte reader allowance; outer owner supplies deadlines/cancellation.
 * Missing/compressed names cannot prove DWARF absent. Failed plans expose no prefix. */
TbSymbolOutcome_e tb_symbol_catalog_plan_step(TbSymbolCatalogPlan_t *plan, size_t max_bytes);
bool tb_symbol_catalog_plan_view(const TbSymbolCatalogPlan_t *plan, TbSymbolCatalogRecipe_t *recipe);
TbSymbolFileFailure_t tb_symbol_catalog_plan_failure(const TbSymbolCatalogPlan_t *plan);
uint64_t tb_symbol_catalog_plan_progress(const TbSymbolCatalogPlan_t *plan);
void tb_symbol_catalog_plan_destroy(TbSymbolCatalogPlan_t *plan);

/* Private version-1 explicit big-endian receipt. No paths, pointers, authority or
 * ABI structures cross the wire. Encode/decode examine at most 64 scopes and
 * associations; malformed shape, unordered/duplicate coordinates or overflow
 * preserve the caller's output. The consumer checks captured job/release scope. */
size_t tb_symbol_catalog_recipe_bytes(const TbSymbolCatalogRecipe_t *recipe);
bool tb_symbol_catalog_recipe_encode(const TbSymbolCatalogRecipe_t *recipe, void *output, size_t bytes);
bool tb_symbol_catalog_recipe_decode(const void *input, size_t bytes, TbSymbolCatalogRecipe_t *recipe);

#endif // THE_BUGGER_SYMBOL_CATALOG_PLAN_H
