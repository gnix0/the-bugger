#ifndef THE_BUGGER_SYMBOL_DWARF_REFERENCES_H
#define THE_BUGGER_SYMBOL_DWARF_REFERENCES_H

#include "symbol/dwarf_semantics.h"
#include "symbol/inherited_reference.h"

typedef struct tb_symbol_dwarf_references TbSymbolDwarfReferences_t;

typedef struct {
    const TbSymbolDwarfSources_t         *sources;
    const TbSymbolDwarfSemantics_t       *semantics;
    const TbSymbolDwarfInfoAssociation_t *associations;
    size_t                                association_count;
    uint64_t                              field;
} TbSymbolDwarfReferencesRequest_t;

typedef enum {
    TB_SYMBOL_DWARF_REFERENCES_PENDING,
    TB_SYMBOL_DWARF_REFERENCES_FOUND,
    TB_SYMBOL_DWARF_REFERENCES_ABSENT,
    TB_SYMBOL_DWARF_REFERENCES_CONFLICT,
    TB_SYMBOL_DWARF_REFERENCES_DEPENDENCY,
    TB_SYMBOL_DWARF_REFERENCES_UNSUPPORTED,
    TB_SYMBOL_DWARF_REFERENCES_MALFORMED,
    TB_SYMBOL_DWARF_REFERENCES_RESOURCE,
    TB_SYMBOL_DWARF_REFERENCES_INVALID,
    TB_SYMBOL_DWARF_REFERENCES_CANCELLED
} TbSymbolDwarfReferencesStatus_e;

typedef enum {
    TB_SYMBOL_DWARF_REFERENCES_NONE,
    TB_SYMBOL_DWARF_REFERENCES_ALLOCATION,
    TB_SYMBOL_DWARF_REFERENCES_OWNERS,
    TB_SYMBOL_DWARF_REFERENCES_SOURCE,
    TB_SYMBOL_DWARF_REFERENCES_ATTRIBUTE,
    TB_SYMBOL_DWARF_REFERENCES_ASSOCIATION,
    TB_SYMBOL_DWARF_REFERENCES_TARGET,
    TB_SYMBOL_DWARF_REFERENCES_PROGRESS
} TbSymbolDwarfReferencesStage_e;

typedef struct {
    TbSymbolDwarfReferencesStage_e  stage;
    TbSymbolReferenceStatus_e       reference_status;
    TbSymbolInheritFailure_t        inheritance;
    TbSymbolReference_t             reference;
    TbSymbolReferenceTarget_t       record;
    size_t                          node;
    size_t                          association;
} TbSymbolDwarfReferencesFailure_t;

/* Composes physical owner selection and native reference validators over ready
 * captured sources and a completed semantic graph. Borrow both owners and the
 * unchanged INFO associations used for that graph through destroy. TYPE and
 * OBJECT_POINTER only; every owner uses its own unit and explicit INFO binding.
 * State and actual graph-sized arenas use the required construction account.
 * No I/O, discovery, target-type equivalence, frontend evidence or authority. */
TbSymbolDwarfReferences_t *tb_symbol_dwarf_references_create(TbSymbolDwarfReferencesRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded primitive/lookup/association/allocation transition, 1..256 steps.
 * Outer jobs retain captured revisions, interests, cancellation and deadlines. */
TbSymbolDwarfReferencesStatus_e tb_symbol_dwarf_references_step(TbSymbolDwarfReferences_t *references,
    size_t max_steps);
/* FOUND/ABSENT only. Borrow complete slots/facts and all dependencies unchanged
 * through destroy. Distinct owners and differing physical targets stay distinct.
 * Physical boundary validation does not establish a semantic type or object formal. */
bool tb_symbol_dwarf_references_view(const TbSymbolDwarfReferences_t *references,
    TbSymbolInheritedReferenceView_t *view);
TbSymbolDwarfReferencesFailure_t tb_symbol_dwarf_references_failure(
    const TbSymbolDwarfReferences_t *references);
bool tb_symbol_dwarf_references_cancel(TbSymbolDwarfReferences_t *references);
uint64_t tb_symbol_dwarf_references_progress(const TbSymbolDwarfReferences_t *references);
/* Caller retires borrowers first. Frees a fixed number of arenas and state;
 * it neither retires borrowed source owners nor invalidates independent facts. */
void tb_symbol_dwarf_references_destroy(TbSymbolDwarfReferences_t *references);

#endif // THE_BUGGER_SYMBOL_DWARF_REFERENCES_H
