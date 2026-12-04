#ifndef THE_BUGGER_SYMBOL_SCALAR_H
#define THE_BUGGER_SYMBOL_SCALAR_H

#include "symbol/reader.h"

enum {
    TB_SYMBOL_SCALAR_BYTES = 8,
    TB_SYMBOL_SCALAR_ENUMS = 64,
    TB_SYMBOL_SCALAR_NAME  = 128,
    TB_SYMBOL_SCALAR_INPUT = 128
};

typedef enum {
    TB_SYMBOL_SCALAR_NONE,
    TB_SYMBOL_SCALAR_UNSIGNED,
    TB_SYMBOL_SCALAR_SIGNED,
    TB_SYMBOL_SCALAR_BOOLEAN,
    TB_SYMBOL_SCALAR_ENUM,
    TB_SYMBOL_SCALAR_POINTER,
    TB_SYMBOL_SCALAR_BINARY32,
    TB_SYMBOL_SCALAR_BINARY64
} TbSymbolScalarKind_e;

typedef struct {
    uint64_t bits;
    char     name[TB_SYMBOL_SCALAR_NAME];
} TbSymbolScalarEnumerator_t;

/* A producer must establish exact type/layout dependencies separately. Shape
 * validation is not representation evidence. Eight-bit bytes, complete scalar
 * objects and two's-complement signed storage only; no bit fields or pointees.
 * Enumerator names are complete, never display-truncated lookup keys. */
typedef struct {
    TbSymbolScalarKind_e        kind;
    TbSymbolByteOrder_e         byte_order;
    unsigned                   bytes;
    bool                       enum_signed;
    bool                       read_only;
    size_t                     enumerators;
    TbSymbolScalarEnumerator_t values[TB_SYMBOL_SCALAR_ENUMS];
} TbSymbolScalarSchema_t;

bool tb_symbol_scalar_schema(const TbSymbolScalarSchema_t *schema);
bool tb_symbol_scalar_bits(const TbSymbolScalarSchema_t *schema, const unsigned char *bytes,
                            size_t count, uint64_t *bits);
/* Pure local formatting; nonnatural bases render the stored bits. Natural enum
 * output explicitly distinguishes unnamed representable values. Floating values
 * use round-trip scientific decimal, with raw NaN sign/payload kept visible. */
bool tb_symbol_scalar_format(const TbSymbolScalarSchema_t *schema, const unsigned char *bytes,
                              size_t count, unsigned base, char *output, size_t capacity);
/* Bounded complete input. Integer/enum storage representability does not prove
 * source-language validity. Float decimal conversion rounds directly to target
 * precision, nearest-even, independently of locale and host FP rounding mode.
 * inf/-inf are explicit; nan/-nan use positive/negative canonical quiet NaN.
 * Failed conversion leaves output unchanged. */
bool tb_symbol_scalar_encode(const TbSymbolScalarSchema_t *schema, const char *input,
                              unsigned char output[TB_SYMBOL_SCALAR_BYTES]);

/* Internal precision-specific integer-arithmetic decimal codec. */
bool tb_symbol_scalar_decimal_parse(const char *input, unsigned bits, uint64_t *value);
bool tb_symbol_scalar_decimal_format(uint64_t value, unsigned bits, char *output, size_t capacity);

#endif // THE_BUGGER_SYMBOL_SCALAR_H
