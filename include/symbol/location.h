#ifndef THE_BUGGER_SYMBOL_LOCATION_H
#define THE_BUGGER_SYMBOL_LOCATION_H

#include "symbol/code_locations.h"
#include "symbol/symbols.h"

typedef enum {
    TB_SYMBOL_LOCATION_COMPLETE,
    TB_SYMBOL_LOCATION_ABSENT,
    TB_SYMBOL_LOCATION_DEPENDENCY,
    TB_SYMBOL_LOCATION_UNSUPPORTED,
    TB_SYMBOL_LOCATION_MALFORMED,
    TB_SYMBOL_LOCATION_INVALID
} TbSymbolLocationStatus_e;

typedef enum { TB_SYMBOL_LOCATION_ADDRESS, TB_SYMBOL_LOCATION_ADDRESS_INDEX } TbSymbolLocationKind_e;

typedef struct {
    unsigned            address_bytes;
    TbSymbolByteOrder_e byte_order;
} TbSymbolLocationEncoding_t;

typedef struct {
    TbSymbolLocationEncoding_t encoding;
    TbSymbolLocationKind_e     kind;
    uint64_t                   value;
} TbSymbolLocationExpression_t;

typedef struct {
    TbSymbolRecordId_t   record;
    TbSymbolElfEntry_t   entry;
    TbSymbolElfSection_t section;
    uint64_t             table_section;
    uint64_t             storage_section;
    uint16_t             object_type;
    unsigned             address_bytes;
} TbSymbolElfLocationRequest_t;

typedef struct {
    TbSymbolRecordId_t record;
    uint64_t           section;
    uint64_t           address;
    uint64_t           bytes;
    bool               code;
} TbSymbolElfLocation_t;

/* The caller has selected one complete expression block from the exact physical
 * location attribute and retains its validation/relocation evidence. At most 11
 * bytes are inspected. Only standalone addr/addrx are interpreted; trailing
 * operations never become an address. Empty blocks describe unavailable storage.
 * No expression evaluation, I/O, relocation, runtime binding or access authority.
 * COMPLETE alone permits the expression output; other outcomes preserve it. */
TbSymbolLocationStatus_e tb_symbol_location_expression(const void *bytes, size_t length,
                                                       TbSymbolLocationEncoding_t    encoding,
                                                       TbSymbolLocationExpression_t *expression);
/* Resolve an already parsed expression against its exact owning unit root.
 * Indexed addresses reuse the same validated CU/address-table binding as code
 * locations. The caller retains the root, table and selected-entry evidence.
 * Missing entries are DEPENDENCY; constx is never an input location kind. */
TbSymbolLocationStatus_e tb_symbol_location_address(TbSymbolLocationExpression_t    expression,
                                                    TbSymbolCodeView_t              root,
                                                    const TbSymbolTableValueView_t *entry, uint64_t *address);
/* Complete linked ELF symbol and selected storage-section views only. The exact
 * physical symbol remains the identity. Ordinary allocated OBJECT/FUNC storage
 * is supported; TLS, IFUNC, undefined/absolute/common/reserved storage and ET_REL
 * are unsupported. Zero-size symbols establish a point, never an object extent.
 * Applicable metadata relocation evidence is an outer preparation obligation. */
TbSymbolLocationStatus_e tb_symbol_location_elf(TbSymbolElfLocationRequest_t request,
                                                TbSymbolElfLocation_t       *location);

#endif // THE_BUGGER_SYMBOL_LOCATION_H
