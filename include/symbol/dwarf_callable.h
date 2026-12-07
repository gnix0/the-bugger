#ifndef THE_BUGGER_SYMBOL_DWARF_CALLABLE_H
#define THE_BUGGER_SYMBOL_DWARF_CALLABLE_H

#include "symbol/callable.h"
#include "symbol/dwarf_parameters.h"
#include "symbol/dwarf_types.h"

typedef struct tb_symbol_dwarf_callable TbSymbolDwarfCallable_t;

typedef struct {
    TbSymbolDwarfTypeRequest_t  type;
    size_t                      parameters;
    size_t                      relationship_records;
    size_t                      signature_bytes;
} TbSymbolDwarfCallableRequest_t;

typedef enum {
    TB_SYMBOL_DWARF_CALLABLE_PENDING,
    TB_SYMBOL_DWARF_CALLABLE_READY,
    TB_SYMBOL_DWARF_CALLABLE_PARTIAL,
    TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED,
    TB_SYMBOL_DWARF_CALLABLE_CONFLICT,
    TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY,
    TB_SYMBOL_DWARF_CALLABLE_MALFORMED,
    TB_SYMBOL_DWARF_CALLABLE_RESOURCE,
    TB_SYMBOL_DWARF_CALLABLE_OPERATIONAL,
    TB_SYMBOL_DWARF_CALLABLE_INVALID,
    TB_SYMBOL_DWARF_CALLABLE_CANCELLED
} TbSymbolDwarfCallableStatus_e;

typedef enum {
    TB_SYMBOL_DWARF_CALLABLE_NONE,
    TB_SYMBOL_DWARF_CALLABLE_ALLOCATION,
    TB_SYMBOL_DWARF_CALLABLE_PARAMETERS,
    TB_SYMBOL_DWARF_CALLABLE_NAMES,
    TB_SYMBOL_DWARF_CALLABLE_LANGUAGE,
    TB_SYMBOL_DWARF_CALLABLE_LOOKUP,
    TB_SYMBOL_DWARF_CALLABLE_SEMANTICS,
    TB_SYMBOL_DWARF_CALLABLE_REFERENCES,
    TB_SYMBOL_DWARF_CALLABLE_FLAG,
    TB_SYMBOL_DWARF_CALLABLE_TYPE,
    TB_SYMBOL_DWARF_CALLABLE_RECIPE,
    TB_SYMBOL_DWARF_CALLABLE_SIGNATURE,
    TB_SYMBOL_DWARF_CALLABLE_PROGRESS
} TbSymbolDwarfCallableStage_e;

typedef struct {
    TbSymbolDwarfCallableStage_e      stage;
    TbSymbolCallableNeed_t            need;
    TbSymbolDwarfParametersFailure_t  parameters;
    TbSymbolDwarfNamesFailure_t       names;
    TbSymbolAttributeResult_t         language;
    TbSymbolReferenceStatus_e         lookup;
    TbSymbolDwarfSemanticFailure_t    semantics;
    TbSymbolDwarfReferencesFailure_t  references;
    TbSymbolInheritedFlagFailure_t    flag;
    TbSymbolDwarfTypeFailure_t        type;
    TbSymbolCallableFailure_t         recipe;
} TbSymbolDwarfCallableFailure_t;

typedef struct {
    TbSymbolArtifactCapture_t  capture;
    TbSymbolDwarfNamesView_t   names;
    TbSymbolCallableView_t     recipe;
    TbSymbolIndexText_t        signature;
} TbSymbolDwarfCallableView_t;

/* type.names.semantics selects an exact callable. Borrow its owner, ready source
 * inventory, directory, descriptor and explicit bindings through bounded discard.
 * The required construction account owns all child state, retained proofs and
 * simultaneous signature storage. Policy supplies bounded composed defaults; limits remain explicit.
 * Signature bytes are descriptive metadata, not a C/C++ declarator, expression,
 * overload-selection proof or runtime/access authority. Raw names stay binary-safe.
 * Partial source/type/member evidence remains explicit in both recipe and text. */
TbSymbolDwarfCallable_t *tb_symbol_dwarf_callable_create(TbSymbolDwarfCallableRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded child/lookup/render action, max_bytes 64..65536; metadata children
 * advance at most 256 steps. Outer jobs own revisions, interests and deadlines. */
TbSymbolDwarfCallableStatus_e tb_symbol_dwarf_callable_step(TbSymbolDwarfCallable_t *callable,
    size_t max_bytes);
/* READY/PARTIAL only, after complete signature preflight and materialization.
 * Views borrow every owner unchanged through discard. No unchecked prefix. */
bool tb_symbol_dwarf_callable_view(const TbSymbolDwarfCallable_t *callable,
    TbSymbolDwarfCallableView_t *view);
/* Stage selects the failed boundary. RECIPE retains its child need/status;
 * nested flag/type diagnostics apply to that need only. NONE makes no claim. */
TbSymbolDwarfCallableFailure_t tb_symbol_dwarf_callable_failure(const TbSymbolDwarfCallable_t *callable);
bool tb_symbol_dwarf_callable_cancel(TbSymbolDwarfCallable_t *callable);
uint64_t tb_symbol_dwarf_callable_progress(const TbSymbolDwarfCallable_t *callable);
/* Revoke getters and retire recipe borrowers first. Release at most one child
 * owner per call. False retains ownership/accounting; true consumes it. */
bool tb_symbol_dwarf_callable_discard(TbSymbolDwarfCallable_t *callable);

#endif // THE_BUGGER_SYMBOL_DWARF_CALLABLE_H
