#ifndef THE_BUGGER_SYMBOL_DWARF_SOURCES_H
#define THE_BUGGER_SYMBOL_DWARF_SOURCES_H

#include "symbol/artifact.h"
#include "symbol/references.h"

typedef struct tb_symbol_dwarf_sources TbSymbolDwarfSources_t;

typedef struct {
    uint64_t               section_index;
    uint64_t               abbrev_section;
    TbSymbolDwarfSection_e kind;
} TbSymbolDwarfSourceSelection_t;

typedef struct {
    size_t scopes;
    size_t units;
    size_t abbreviations;
    size_t dies;
    size_t attributes;
} TbSymbolDwarfSourceLimits_t;

typedef struct {
    TbSymbolArtifactCapture_t              capture;
    TbSymbolSectionsView_t                 directory;
    const TbSymbolDwarfSourceSelection_t  *selections;
    size_t                                count;
    int                                   descriptor;
    TbSymbolDwarfSourceLimits_t            limits;
} TbSymbolDwarfSourcesRequest_t;

typedef enum {
    TB_SYMBOL_SOURCE_AVAILABLE,
    TB_SYMBOL_SOURCE_UNSUPPORTED,
    TB_SYMBOL_SOURCE_DEPENDENCY
} TbSymbolDwarfSourceAvailability_e;

typedef enum {
    TB_SYMBOL_SOURCE_NONE,
    TB_SYMBOL_SOURCE_SELECTION,
    TB_SYMBOL_SOURCE_RESOURCE,
    TB_SYMBOL_SOURCE_HEADERS,
    TB_SYMBOL_SOURCE_ABBREVIATION,
    TB_SYMBOL_SOURCE_DIES,
    TB_SYMBOL_SOURCE_MISSING_ABBREVIATION
} TbSymbolDwarfSourceReason_e;

typedef struct {
    TbSymbolDwarfSourceSelection_t    selection;
    TbSymbolDwarfSourceAvailability_e availability;
    TbSymbolUnitsView_t               units;
    size_t                           first_unit;
    size_t                           unit_count;
    TbSymbolUnitsFailure_t            failure;
} TbSymbolDwarfSourceScope_t;

typedef struct {
    TbSymbolDwarfSourceAvailability_e availability;
    TbSymbolDwarfSourceReason_e       reason;
    size_t                           scope_index;
    uint64_t                         unit_index;
    TbSymbolUnitsView_t               units;
    TbSymbolDiesView_t                tree;
    const TbSymbolAbbrev_t           *abbrev;
    TbSymbolAbbrevFailure_t           abbreviation_failure;
    TbSymbolDiesFailure_t             die_failure;
} TbSymbolDwarfSourceView_t;

typedef struct {
    size_t scopes;
    size_t unsupported_scopes;
    size_t units;
    size_t available_units;
    size_t unsupported_units;
    size_t dependent_units;
    size_t abbreviations;
    size_t dies;
    size_t attributes;
} TbSymbolDwarfSourceCoverage_t;

typedef struct {
    TbSymbolDwarfSourceReason_e reason;
    uint64_t                   section;
    uint64_t                   unit_offset;
    TbSymbolUnitsFailure_t      headers;
    TbSymbolAbbrevFailure_t     abbreviation;
    TbSymbolDiesFailure_t       dies;
} TbSymbolDwarfSourceFailure_t;

/* Helper-local cache over a complete validated linked-ELF directory and exact
 * frozen backing/descriptor. Explicit section classification and abbreviation
 * association only: UINT64_MAX means missing abbreviation dependency. No source
 * reopening, section-name discovery, companion admission or semantic inference.
 * Copy selections cooperatively; duplicates conflict even if their roles agree.
 * Keep selections unchanged through construction; borrow the complete directory,
 * descriptor and content lease through complete bounded discard.
 * Required cache account owns every allocation, retained reader capacity and
 * concurrent child construction. All count ceilings are explicit and positive;
 * policy supplies bounded composed defaults. Native prepasses use the same allocation
 * account/deadline; count ceilings are checked before adopting complete children. */
TbSymbolDwarfSources_t *tb_symbol_dwarf_sources_create(TbSymbolDwarfSourcesRequest_t request,
    TbSymbolBudget_t *cache);
/* One bounded selection, child-decoder, key comparison or state transition;
 * max_bytes is 64..65536. Invalid calls preserve state. Outer owner supplies
 * cancellation, deadlines, consumer interests and captured-revision checks.
 * Share abbreviation objects only by exact section/offset/version, never names.
 * Complete supported children or typed coverage/dependency only; malformed,
 * operational, descriptor/protection and resource failures expose no prefix. */
TbSymbolOutcome_e tb_symbol_dwarf_sources_step(TbSymbolDwarfSources_t *sources, size_t max_bytes);
bool tb_symbol_dwarf_sources_ready(const TbSymbolDwarfSources_t *sources);
bool tb_symbol_dwarf_sources_capture(const TbSymbolDwarfSources_t *sources,
    TbSymbolArtifactCapture_t *capture);
bool tb_symbol_dwarf_sources_coverage(const TbSymbolDwarfSources_t *sources,
    TbSymbolDwarfSourceCoverage_t *coverage);
/* SUCCESS only; all returned pointers borrow the source owner through discard.
 * Scope.units is complete only when scope availability is AVAILABLE. Unit.units
 * always identifies a complete header inventory; tree/abbrev require AVAILABLE.
 * Unknown headers, unsupported schemas/bodies and missing associations retain
 * their exact unit/header identity. No semantic type/definition/name, independent
 * frontend evidence, Source correspondence, runtime binding or access authority. */
bool tb_symbol_dwarf_sources_scope(const TbSymbolDwarfSources_t *sources, size_t index,
    TbSymbolDwarfSourceScope_t *scope);
bool tb_symbol_dwarf_sources_unit(const TbSymbolDwarfSources_t *sources, size_t index,
    TbSymbolDwarfSourceView_t *unit);
TbSymbolDwarfSourceFailure_t tb_symbol_dwarf_sources_failure(const TbSymbolDwarfSources_t *sources);
bool tb_symbol_dwarf_sources_cancel(TbSymbolDwarfSources_t *sources);
uint64_t tb_symbol_dwarf_sources_progress(const TbSymbolDwarfSources_t *sources);
/* Immediately revokes borrowed views/lookups. One child decoder per call, then
 * arrays/bookkeeping; DIE borrowers retire before abbreviations/header owners.
 * False retains ownership/accounting and requires another call. True consumes
 * the owner; do not use it again. Caller retires all borrowers before starting.
 * Reclamation does not invalidate independently owned frontend evidence. */
bool tb_symbol_dwarf_sources_discard(TbSymbolDwarfSources_t *sources);

typedef struct {
    const TbSymbolDwarfSources_t *sources;
    TbSymbolReferenceTarget_t     key;
    TbSymbolReferenceTarget_t     target;
    TbSymbolTypeReference_t       type;
    TbSymbolReferenceNeed_t       need;
    TbSymbolDwarfSourceView_t     source;
    size_t                       scope_index;
    size_t                       unit_index;
    uint64_t                     progress;
    unsigned                     phase;
    TbSymbolReferenceStatus_e     status;
    bool                         initialized;
} TbSymbolDwarfSourceLookup_t;

/* Caller-owned/accounted private state, borrowing a ready unchanged source owner
 * through discard. No allocation/I/O. Failed initialization preserves state.
 * Physical coordinates are exact; entry_index is reconstructed, not identity.
 * Signature references must be prepared from validated attributes. Uniqueness
 * requires the complete captured inventory, including unsupported coverage.
 * ref_addr callers first select their explicit INFO scope via reference_info;
 * this broker never guesses an info section, companion or replacement record. */
TbSymbolReferenceStatus_e tb_symbol_dwarf_source_record_init(TbSymbolDwarfSourceLookup_t *lookup,
    const TbSymbolDwarfSources_t *sources, TbSymbolReferenceTarget_t record);
TbSymbolReferenceStatus_e tb_symbol_dwarf_source_type_init(TbSymbolDwarfSourceLookup_t *lookup,
    const TbSymbolDwarfSources_t *sources, TbSymbolReference_t reference);
/* 1..256 bounded scope/header/DIE-lookup actions. No prefix/first-match result.
 * FOUND proves an exact physical DIE boundary, not semantic type agreement. */
TbSymbolReferenceStatus_e tb_symbol_dwarf_source_lookup_step(TbSymbolDwarfSourceLookup_t *lookup,
    unsigned max_steps);
bool tb_symbol_dwarf_source_lookup_view(const TbSymbolDwarfSourceLookup_t *lookup,
    TbSymbolDwarfSourceView_t *source, TbSymbolReferenceTarget_t *target);

#endif // THE_BUGGER_SYMBOL_DWARF_SOURCES_H
