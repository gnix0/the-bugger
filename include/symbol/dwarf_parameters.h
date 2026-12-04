#ifndef THE_BUGGER_SYMBOL_DWARF_PARAMETERS_H
#define THE_BUGGER_SYMBOL_DWARF_PARAMETERS_H

#include "symbol/dwarf_semantics.h"
#include "symbol/parameter_source.h"

typedef struct tb_symbol_dwarf_parameters TbSymbolDwarfParameters_t;

typedef struct {
    const TbSymbolDwarfSources_t         *sources;
    const TbSymbolDwarfSemantics_t       *semantics;
    const TbSymbolDwarfInfoAssociation_t *associations;
    size_t                               association_count;
    TbSymbolDwarfSemanticLimits_t         limits;
    /* Aggregate physical parameters (including variadic markers) and graph nodes. */
    size_t                               parameters;
    size_t                               relationship_records;
} TbSymbolDwarfParametersRequest_t;

typedef enum {
    TB_SYMBOL_DWARF_PARAMETERS_PENDING,
    TB_SYMBOL_DWARF_PARAMETERS_READY,
    TB_SYMBOL_DWARF_PARAMETERS_PARTIAL,
    TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY,
    TB_SYMBOL_DWARF_PARAMETERS_UNSUPPORTED,
    TB_SYMBOL_DWARF_PARAMETERS_CONFLICT,
    TB_SYMBOL_DWARF_PARAMETERS_MALFORMED,
    TB_SYMBOL_DWARF_PARAMETERS_RESOURCE,
    TB_SYMBOL_DWARF_PARAMETERS_INVALID,
    TB_SYMBOL_DWARF_PARAMETERS_CANCELLED
} TbSymbolDwarfParametersStatus_e;

typedef enum {
    TB_SYMBOL_DWARF_PARAMETERS_NONE,
    TB_SYMBOL_DWARF_PARAMETERS_ALLOCATION,
    TB_SYMBOL_DWARF_PARAMETERS_LOOKUP,
    TB_SYMBOL_DWARF_PARAMETERS_INVENTORY,
    TB_SYMBOL_DWARF_PARAMETERS_RELATIONSHIPS,
    TB_SYMBOL_DWARF_PARAMETERS_CORRESPONDENCE,
    TB_SYMBOL_DWARF_PARAMETERS_SELECTION,
    TB_SYMBOL_DWARF_PARAMETERS_PROGRESS
} TbSymbolDwarfParametersStage_e;

typedef struct {
    TbSymbolDwarfParametersStage_e stage;
    size_t                         scope;
    size_t                         parameter;
    TbSymbolReferenceStatus_e       lookup;
    TbSymbolParametersFailure_t     inventory;
    TbSymbolDwarfSemanticFailure_t  relationships;
    TbSymbolParameterLinksFailure_t correspondence;
    TbSymbolParameterSourceFailure_t selection;
} TbSymbolDwarfParametersFailure_t;

typedef struct {
    TbSymbolArtifactCapture_t     capture;
    TbSymbolReferenceTarget_t     selected;
    TbSymbolParameterSourceView_t source;
} TbSymbolDwarfParametersView_t;

/* Helper-local composition over unchanged ready sources and a completed callable
 * semantic context. Borrow both owners and the explicit INFO associations through
 * bounded discard. Associations must describe the same captured interpretation
 * used for the supplied semantic context. Positive count ceilings and child limits
 * are explicit; policy supplies composed defaults. Every allocation uses construction.
 * No I/O, discovery, type decoding, signature rendering or live authority. */
TbSymbolDwarfParameters_t *tb_symbol_dwarf_parameters_create(TbSymbolDwarfParametersRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded child or allocation transition; max_steps is 1..256. Outer jobs
 * retain revisions, deadlines, consumer interests and cancellation supervision. */
TbSymbolDwarfParametersStatus_e tb_symbol_dwarf_parameters_step(TbSymbolDwarfParameters_t *parameters,
    size_t max_steps);
/* READY/PARTIAL only. Physical inventories, explicit parameter correspondence and
 * source selection borrow this owner and all source dependencies through discard.
 * Partial source-list reasons never become a complete signature. No positional,
 * name or type matching, list concatenation or automatic object-argument removal. */
bool tb_symbol_dwarf_parameters_view(const TbSymbolDwarfParameters_t *parameters,
    TbSymbolDwarfParametersView_t *view);
TbSymbolDwarfParametersFailure_t tb_symbol_dwarf_parameters_failure(
    const TbSymbolDwarfParameters_t *parameters);
bool tb_symbol_dwarf_parameters_cancel(TbSymbolDwarfParameters_t *parameters);
uint64_t tb_symbol_dwarf_parameters_progress(const TbSymbolDwarfParameters_t *parameters);
/* Revoke getters immediately; retire borrowers before at most one child owner or
 * inventory per call. False retains ownership/accounting, true consumes it. */
bool tb_symbol_dwarf_parameters_discard(TbSymbolDwarfParameters_t *parameters);

#endif // THE_BUGGER_SYMBOL_DWARF_PARAMETERS_H
