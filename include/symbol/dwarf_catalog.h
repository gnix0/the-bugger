#ifndef THE_BUGGER_SYMBOL_DWARF_CATALOG_H
#define THE_BUGGER_SYMBOL_DWARF_CATALOG_H

#include "symbol/dwarf_provenance.h"
#include "symbol/search.h"

typedef struct tb_symbol_dwarf_catalog TbSymbolDwarfCatalog_t;

typedef struct {
    TbSymbolDwarfProvenanceRequest_t      provenance;
    const TbSymbolDwarfInfoAssociation_t *associations;
    size_t                                association_count;
    TbSymbolDwarfSemanticLimits_t         limits;
    TbSymbolCompanionOrigin_e             origin;
    TbSymbolMatchText_t                   origin_path;
    size_t                                entry_limit;
} TbSymbolDwarfCatalogRequest_t;

typedef struct {
    TbSymbolBudget_t *construction;
    TbSymbolBudget_t *index;
} TbSymbolDwarfCatalogBudgets_t;

typedef enum {
    TB_SYMBOL_DWARF_CATALOG_PENDING,
    TB_SYMBOL_DWARF_CATALOG_READY,
    TB_SYMBOL_DWARF_CATALOG_DEPENDENCY,
    TB_SYMBOL_DWARF_CATALOG_CONFLICT,
    TB_SYMBOL_DWARF_CATALOG_MALFORMED,
    TB_SYMBOL_DWARF_CATALOG_RESOURCE,
    TB_SYMBOL_DWARF_CATALOG_OPERATIONAL,
    TB_SYMBOL_DWARF_CATALOG_INVALID,
    TB_SYMBOL_DWARF_CATALOG_CANCELLED
} TbSymbolDwarfCatalogStatus_e;

typedef struct {
    TbSymbolDwarfSourceCoverage_t  sources;
    size_t                         candidates;
    size_t                         definitions;
    size_t                         declarations;
    size_t                         functions;
    size_t                         nonlocal_data;
    size_t                         local_data;
    size_t                         inline_instances;
    size_t                         unsupported_records;
    size_t                         partial_names;
    size_t                         partial_sources;
    size_t                         source_derivations;
} TbSymbolDwarfCatalogCoverage_t;

typedef enum {
    TB_SYMBOL_DWARF_CATALOG_NONE,
    TB_SYMBOL_DWARF_CATALOG_CAPTURE,
    TB_SYMBOL_DWARF_CATALOG_PREFLIGHT,
    TB_SYMBOL_DWARF_CATALOG_ALLOCATION,
    TB_SYMBOL_DWARF_CATALOG_SEMANTICS,
    TB_SYMBOL_DWARF_CATALOG_NAMES,
    TB_SYMBOL_DWARF_CATALOG_SOURCE,
    TB_SYMBOL_DWARF_CATALOG_ADOPTION,
    TB_SYMBOL_DWARF_CATALOG_INDEX
} TbSymbolDwarfCatalogStage_e;

typedef struct {
    TbSymbolDwarfCatalogStage_e       stage;
    TbSymbolReferenceTarget_t         record;
    TbSymbolDwarfSemanticStatus_e     semantic_status;
    TbSymbolDwarfSemanticFailure_t    semantics;
    TbSymbolDwarfNamesStatus_e        name_status;
    TbSymbolDwarfNamesFailure_t       names;
    TbSymbolDwarfProvenanceStatus_e   source_status;
    TbSymbolDwarfProvenanceFailure_t  source;
    TbSymbolOutcome_e                 index;
} TbSymbolDwarfCatalogFailure_t;

/* Helper-local captured ready DWARF sources, explicit INFO associations, section
 * roles and frozen descriptor only. provenance.metadata.semantics must be NULL:
 * each selected physical record receives its own owned semantic context.
 * Pin every borrowed input through bounded discard. Positive ceilings and both
 * required accounts are explicit; policy supplies composed defaults. entry_limit counts
 * every subprogram/variable candidate before role/locality filtering. Arrays use
 * actual captured candidate counts. No acquisition, section discovery or GDB.
 * Definitions and declarations are retained separately; queries opt into the
 * latter. Functions and proven nonlocal data only; inline instances stay details.
 * Named types, local variables and unknown locality introduce no search category. */
TbSymbolDwarfCatalog_t *tb_symbol_dwarf_catalog_create(TbSymbolDwarfCatalogRequest_t request,
    TbSymbolDwarfCatalogBudgets_t budgets);
/* One bounded producer, copy, adoption, inventory or cleanup action; 64..65536
 * bytes and <=256 metadata steps per child. Outer jobs retain interests, request
 * identity, deadlines and revision checks. No prefix on cancellation or failure. */
TbSymbolDwarfCatalogStatus_e tb_symbol_dwarf_catalog_step(TbSymbolDwarfCatalog_t *catalog,
    size_t max_bytes);
/* READY only. Unsupported framed source inventories/semantic profiles and
 * partial name/source fields retain explicit coverage; no artifact-wide
 * completeness or independent frontend validation evidence follows. Malformed,
 * conflicting or missing required supported dependencies fail the whole build. */
bool tb_symbol_dwarf_catalog_coverage(const TbSymbolDwarfCatalog_t *catalog,
    TbSymbolDwarfCatalogCoverage_t *coverage);
/* Once, READY only, after all temporary producer/record ownership has retired.
 * The index account outlives its transferred index; complete owned names and all
 * source derivations survive provider/source-cache destruction. No authority or
 * independent validation-evidence lease transfers with reconstructible metadata. */
TbSymbolIndex_t *tb_symbol_dwarf_catalog_take_index(TbSymbolDwarfCatalog_t *catalog);
TbSymbolDwarfCatalogFailure_t tb_symbol_dwarf_catalog_failure(const TbSymbolDwarfCatalog_t *catalog);
bool tb_symbol_dwarf_catalog_cancel(TbSymbolDwarfCatalog_t *catalog);
uint64_t tb_symbol_dwarf_catalog_progress(const TbSymbolDwarfCatalog_t *catalog);
/* Revokes getters; retires index borrowers before at most one child/record group
 * per call. False retains ownership/accounting and requires another call. */
bool tb_symbol_dwarf_catalog_discard(TbSymbolDwarfCatalog_t *catalog);

#endif // THE_BUGGER_SYMBOL_DWARF_CATALOG_H
