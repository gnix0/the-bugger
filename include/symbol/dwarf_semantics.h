#ifndef THE_BUGGER_SYMBOL_DWARF_SEMANTICS_H
#define THE_BUGGER_SYMBOL_DWARF_SEMANTICS_H

#include "symbol/dwarf_sources.h"
#include "symbol/entities.h"
#include "symbol/inline_scope.h"
#include "symbol/locality.h"

typedef struct tb_symbol_dwarf_semantics TbSymbolDwarfSemantics_t;

/* Explicit source-scope -> INFO-scope association for ref_addr relationships.
 * Indices refer to this exact captured source inventory, never pathnames. */
typedef struct {
    size_t source_scope;
    size_t info_scope;
} TbSymbolDwarfInfoAssociation_t;

/* Whole scope-node/edge arenas, per-scope relationship graph capacity, and
 * physical inline-ancestry fact capacity. The account independently bounds the
 * aggregate of all retained proofs, state and concurrent construction. */
typedef struct {
    size_t scope_nodes;
    size_t scope_edges;
    size_t relationship_nodes;
    size_t inline_facts;
} TbSymbolDwarfSemanticLimits_t;

typedef struct {
    const TbSymbolDwarfSources_t          *sources;
    TbSymbolReferenceTarget_t              selected;
    const TbSymbolDwarfInfoAssociation_t  *associations;
    size_t                                association_count;
    TbSymbolDwarfSemanticLimits_t          limits;
} TbSymbolDwarfSemanticsRequest_t;

typedef enum {
    TB_SYMBOL_SEMANTIC_PENDING,
    TB_SYMBOL_SEMANTIC_READY,
    TB_SYMBOL_SEMANTIC_DEPENDENCY,
    TB_SYMBOL_SEMANTIC_UNSUPPORTED,
    TB_SYMBOL_SEMANTIC_CONFLICT,
    TB_SYMBOL_SEMANTIC_MALFORMED,
    TB_SYMBOL_SEMANTIC_RESOURCE,
    TB_SYMBOL_SEMANTIC_INVALID,
    TB_SYMBOL_SEMANTIC_CANCELLED
} TbSymbolDwarfSemanticStatus_e;

typedef enum {
    TB_SYMBOL_SEMANTIC_NONE,
    TB_SYMBOL_SEMANTIC_ASSOCIATION,
    TB_SYMBOL_SEMANTIC_LOOKUP,
    TB_SYMBOL_SEMANTIC_ALLOCATION,
    TB_SYMBOL_SEMANTIC_PROGRESS,
    TB_SYMBOL_SEMANTIC_ENTITY,
    TB_SYMBOL_SEMANTIC_RELATIONSHIPS,
    TB_SYMBOL_SEMANTIC_CONTEXT,
    TB_SYMBOL_SEMANTIC_SCOPE,
    TB_SYMBOL_SEMANTIC_LOCALITY,
    TB_SYMBOL_SEMANTIC_INLINE
} TbSymbolDwarfSemanticStage_e;

typedef struct {
    TbSymbolDwarfSemanticStage_e stage;
    TbSymbolReferenceTarget_t    record;
    TbSymbolReferenceStatus_e    lookup_status;
    TbSymbolEntityStatus_e       entity_status;
    TbSymbolEntityField_e        entity_field;
    TbSymbolAttributeResult_t    entity_selection;
    TbSymbolGraphStatus_e        graph_status;
    TbSymbolGraphFailure_t       graph;
    TbSymbolContextStatus_e      context_status;
    TbSymbolContextFailure_t     context;
    TbSymbolScopeStatus_e        scope_status;
    TbSymbolScopeFailure_t       scope;
    TbSymbolLocalityStatus_e     locality_status;
    TbSymbolLocalityFailure_t    locality;
    TbSymbolInlineScopeStatus_e  inline_status;
    TbSymbolInlineScopeFailure_t inline_scope;
    size_t                      association_index;
} TbSymbolDwarfSemanticFailure_t;

typedef struct {
    TbSymbolArtifactCapture_t  capture;
    TbSymbolReferenceTarget_t  selected;
    TbSymbolDwarfSourceView_t  source;
    TbSymbolEntityView_t       entity;
    TbSymbolEntityRole_e       role;
    TbSymbolScopeView_t        scopes;
    TbSymbolLocalityView_t     locality;
    TbSymbolInlineScopeView_t  inline_scope;
} TbSymbolDwarfSemanticView_t;

/* Helper-local complete semantic context for one exact physical record. Borrows
 * ready sources and unchanged association array through bounded discard. The
 * enclosing owner pins source/content lifetimes, captured revisions and interests.
 * Constructor allocates state only; entry_index is reconstructed by exact lookup.
 * All positive capacities and the construction account are explicit. Policy
 * supplies a bounded composed profile. Arenas are capped by captured inventories;
 * relationship/context construction reuses one bounded workspace. Each requested
 * scope retains only its complete graph nodes and context anchors, copied in
 * bounded steps before borrowing. All retained capacity, state and simultaneous
 * construction remain charged. */
TbSymbolDwarfSemantics_t *tb_symbol_dwarf_semantics_create(TbSymbolDwarfSemanticsRequest_t request,
    TbSymbolBudget_t *construction);
/* 1..256 bounded metadata actions per primitive; one primitive, dependency,
 * association or allocation transition per call. No I/O, discovery or recursion.
 * Outer job owns deadlines, watchdog, cancellation and captured revisions.
 * Wrong service arguments preserve state; failures expose no completed prefix. */
TbSymbolDwarfSemanticStatus_e tb_symbol_dwarf_semantics_step(TbSymbolDwarfSemantics_t *semantics,
    size_t max_steps);
/* READY only, borrowed unchanged until discard. Direct declaration role is never
 * inherited. Locality uses every validated declaration-context alternative;
 * inline ancestry remains an independent physical claim. OTHER/inline records
 * introduce no search category. Names, signatures, nonlocal data eligibility,
 * storage/code existence, location correspondence and access remain separate
 * consumer decisions. No independent frontend evidence or action authority. */
bool tb_symbol_dwarf_semantics_view(const TbSymbolDwarfSemantics_t *semantics,
    TbSymbolDwarfSemanticView_t *view);
/* Stage selects meaningful nested diagnostics; NONE supplies no failure claim.
 * Record coordinates apply after lookup begins; association_index applies to
 * association failures. Other nested fields are not independently validated. */
TbSymbolDwarfSemanticFailure_t tb_symbol_dwarf_semantics_failure(const TbSymbolDwarfSemantics_t *semantics);
bool tb_symbol_dwarf_semantics_cancel(TbSymbolDwarfSemantics_t *semantics);
uint64_t tb_symbol_dwarf_semantics_progress(const TbSymbolDwarfSemantics_t *semantics);
/* Caller retires all borrowed views before starting. Revokes result access
 * immediately. Retires scope borrowers before releasing at most one retained
 * proof per call. False retains ownership and requires more
 * calls; true consumes the owner. Independent frontend evidence is unaffected. */
bool tb_symbol_dwarf_semantics_discard(TbSymbolDwarfSemantics_t *semantics);

#endif // THE_BUGGER_SYMBOL_DWARF_SEMANTICS_H
