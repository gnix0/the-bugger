#ifndef THE_BUGGER_SYMBOL_ORDER_H
#define THE_BUGGER_SYMBOL_ORDER_H

#include "symbol/index.h"

typedef struct {
    size_t   source;
    size_t   offset;
    unsigned field;
} TbSymbolOrder_t;

/* Common full-field display order for immutable validated index records. Zero
 * initializes a comparison; retain operands unchanged until true. Each call
 * inspects at most allowance bytes across both operands (64..65536). No summary,
 * locale, allocation or source access participates. Reset state for a new pair. */
bool tb_symbol_order_step(TbSymbolOrder_t *state, const TbSymbolIndexRecord_t *a,
                          const TbSymbolIndexRecord_t *b, size_t allowance, int *order);
int tb_symbol_order_identity(TbSymbolRecordId_t left, TbSymbolRecordId_t right);

#endif // THE_BUGGER_SYMBOL_ORDER_H
