#ifndef THE_BUGGER_SYMBOL_SOURCE_LOCATIONS_H
#define THE_BUGGER_SYMBOL_SOURCE_LOCATIONS_H

#include "symbol/discovery.h"
#include "symbol/prepared.h"

typedef struct tb_symbol_source_locations TbSymbolSourceLocations_t;

typedef struct {
    TbSymbolDiscoveryBuild_t      recipe;
    TbSymbolSectionsView_t        directory;
    const TbSymbolDwarfSources_t *sources;
    TbSymbolPreparedLocation_t    source;
    uint64_t                      line;
    size_t                        capacity;
    int                           descriptor;
} TbSymbolSourceLocationsRequest_t;

typedef struct {
    uint64_t row;
    uint64_t section;
    uint64_t address;
    uint64_t operation;
} TbSymbolCompiledLocation_t;

typedef struct {
    TbSymbolArtifactCapture_t         capture;
    TbSymbolPreparedLocation_t        source;
    const TbSymbolCompiledLocation_t *locations;
    size_t                            count;
    uint64_t                          requested_line;
    uint64_t                          line;
    uint64_t                          line_section;
    uint64_t                          line_offset;
    uint64_t                          line_bytes;
    uint64_t                          line_section_bytes;
    uint64_t                          record_section_bytes;
    uint64_t                          source_section_bytes;
} TbSymbolSourceLocationsView_t;

/* Helper-only composition of existing exact semantic/provenance/line decoders.
 * Borrow the frozen directory, complete ready sources, recipe and full recorded
 * Source selection unchanged through discard. Constructor performs no I/O.
 * A complete chosen physical owner/path derivation selects one CU/file inventory,
 * never other units with matching paths or names. No source-file read, runtime
 * resolution, nearby-line consent or target operation is performed here. */
TbSymbolSourceLocations_t *tb_symbol_source_locations_create(TbSymbolSourceLocationsRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded decoder/read or metadata transition, 64..65536 bytes. All rows of
 * the chosen compiled line remain distinct, including repeated addresses. A later
 * compiled line is a proposal only; the caller must obtain explicit confirmation.
 * Exhaustion, unsupported matching rows or malformed data publishes no prefix. */
TbSymbolOutcome_e tb_symbol_source_locations_step(TbSymbolSourceLocations_t *locations, size_t max_bytes);
bool tb_symbol_source_locations_view(const TbSymbolSourceLocations_t *locations,
    TbSymbolSourceLocationsView_t *view);
TbSymbolFileFailure_t tb_symbol_source_locations_failure(const TbSymbolSourceLocations_t *locations);
uint64_t tb_symbol_source_locations_progress(const TbSymbolSourceLocations_t *locations);
/* Bounded child retirement; false retains the remaining ownership/accounting. */
bool tb_symbol_source_locations_discard(TbSymbolSourceLocations_t *locations);

#endif // THE_BUGGER_SYMBOL_SOURCE_LOCATIONS_H
