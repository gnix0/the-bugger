#ifndef THE_BUGGER_SYMBOL_DWARF_TYPES_H
#define THE_BUGGER_SYMBOL_DWARF_TYPES_H

#include "symbol/dwarf_names.h"
#include "symbol/dwarf_references.h"
#include "symbol/type_recipe.h"

typedef struct tb_symbol_dwarf_type TbSymbolDwarfType_t;

typedef struct {
    TbSymbolDwarfNamesRequest_t           names;
    const TbSymbolDwarfInfoAssociation_t *associations;
    size_t                                association_count;
    TbSymbolDwarfSemanticLimits_t         limits;
    size_t                                nodes;
} TbSymbolDwarfTypeRequest_t;

typedef enum {
    TB_SYMBOL_DWARF_TYPE_PENDING,
    TB_SYMBOL_DWARF_TYPE_READY,
    TB_SYMBOL_DWARF_TYPE_PARTIAL,
    TB_SYMBOL_DWARF_TYPE_UNSUPPORTED,
    TB_SYMBOL_DWARF_TYPE_CONFLICT,
    TB_SYMBOL_DWARF_TYPE_DEPENDENCY,
    TB_SYMBOL_DWARF_TYPE_MALFORMED,
    TB_SYMBOL_DWARF_TYPE_RESOURCE,
    TB_SYMBOL_DWARF_TYPE_OPERATIONAL,
    TB_SYMBOL_DWARF_TYPE_INVALID,
    TB_SYMBOL_DWARF_TYPE_CANCELLED
} TbSymbolDwarfTypeStatus_e;

typedef enum {
    TB_SYMBOL_DWARF_TYPE_NONE,
    TB_SYMBOL_DWARF_TYPE_ALLOCATION,
    TB_SYMBOL_DWARF_TYPE_SEMANTICS,
    TB_SYMBOL_DWARF_TYPE_REFERENCES,
    TB_SYMBOL_DWARF_TYPE_NAMES,
    TB_SYMBOL_DWARF_TYPE_RECIPE,
    TB_SYMBOL_DWARF_TYPE_PROGRESS
} TbSymbolDwarfTypeStage_e;

typedef struct {
    TbSymbolDwarfTypeStage_e          stage;
    size_t                            node;
    TbSymbolDwarfSemanticFailure_t    semantics;
    TbSymbolDwarfReferencesFailure_t  references;
    TbSymbolDwarfNamesFailure_t       names;
    TbSymbolTypeRecipeFailure_t       recipe;
} TbSymbolDwarfTypeFailure_t;

typedef struct {
    TbSymbolArtifactCapture_t  capture;
    TbSymbolTypeRecipeView_t   recipe;
    TbSymbolDwarfNamesView_t   leaf;
    bool                       leaf_available;
} TbSymbolDwarfTypeView_t;

/* Composes the native type recipe, exact references, semantic contexts and full
 * names. names.semantics selects an exact physical type record; borrow that owner,
 * ready sources, directory, explicit section/INFO bindings and frozen descriptor
 * unchanged through bounded discard. Same section-role profile as dwarf_names.
 * Required construction account charges all retained child/state/arena capacity.
 * Positive node ceiling is capped by captured DIE count; policy supplies a bounded composed profile.
 * No member-layout/ABI/type equivalence, expression, runtime or access authority. */
TbSymbolDwarfType_t *tb_symbol_dwarf_type_create(TbSymbolDwarfTypeRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded child/allocation transition; max_bytes is 64..65536. Metadata
 * children use at most 256 steps. Unadvanced file reads do not advance progress.
 * Outer job owns captured revisions, cancellation, interests and deadlines. */
TbSymbolDwarfTypeStatus_e tb_symbol_dwarf_type_step(TbSymbolDwarfType_t *type, size_t max_bytes);
/* READY/PARTIAL only, all fields borrowed unchanged through discard. Unsupported
 * constructors, missing pointee type and alternative physical targets retain the
 * recipe's explicit partial reason. Anonymous/unsupported leaf names remain
 * unavailable profiles, never a fabricated complete spelling. */
bool tb_symbol_dwarf_type_view(const TbSymbolDwarfType_t *type, TbSymbolDwarfTypeView_t *view);
TbSymbolDwarfTypeFailure_t tb_symbol_dwarf_type_failure(const TbSymbolDwarfType_t *type);
bool tb_symbol_dwarf_type_cancel(TbSymbolDwarfType_t *type);
uint64_t tb_symbol_dwarf_type_progress(const TbSymbolDwarfType_t *type);
/* Revoke getters and retire recipe borrowers first, then at most one child owner
 * per call. False retains ownership; true consumes it. Caller retires views first. */
bool tb_symbol_dwarf_type_discard(TbSymbolDwarfType_t *type);

#endif // THE_BUGGER_SYMBOL_DWARF_TYPES_H
