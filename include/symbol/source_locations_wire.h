#ifndef THE_BUGGER_SYMBOL_SOURCE_LOCATIONS_WIRE_H
#define THE_BUGGER_SYMBOL_SOURCE_LOCATIONS_WIRE_H

#include "symbol/source_locations.h"

enum {
    TB_SYMBOL_SOURCE_REQUEST_BYTES = 128,
    TB_SYMBOL_SOURCE_RESULT_BYTES  = 248,
    TB_SYMBOL_SOURCE_ROW_BYTES     = 32,
    TB_SYMBOL_SOURCE_COMPILED_LIMIT = 256
};

typedef struct {
    TbSymbolPreparedLocation_t source;
    uint64_t                   line;
    size_t                     capacity;
    TbSymbolMatchText_t         recipe;
} TbSymbolSourceLocationsEnvelope_t;

/* Private versioned schemas. Paths include exactly one terminal NUL; physical
 * identities and captured provenance remain explicit. Input/output must not
 * overlap. Decoded strings and recipe borrow the unchanged input packet. */
size_t tb_symbol_source_request_size(TbSymbolSourceLocationsEnvelope_t request);
bool tb_symbol_source_request_encode(TbSymbolSourceLocationsEnvelope_t request, void *output, size_t bytes);
bool tb_symbol_source_request_decode(TbSymbolMatchText_t packet, TbSymbolSourceLocationsEnvelope_t *request);
size_t tb_symbol_source_result_size(TbSymbolSourceLocationsView_t result);
bool tb_symbol_source_result_encode(TbSymbolSourceLocationsView_t result, void *output, size_t bytes);
/* Validate the entire packet and caller capacity before changing either output.
 * Importers additionally require exact work/capture/selection and helper release.
 * The output view borrows caller-owned rows and the input's complete path. */
bool tb_symbol_source_result_decode(TbSymbolMatchText_t packet, TbSymbolCompiledLocation_t *rows,
    size_t capacity, TbSymbolSourceLocationsView_t *result);

#endif // THE_BUGGER_SYMBOL_SOURCE_LOCATIONS_WIRE_H
