#include "symbol/order.h"

#include <string.h>

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters) -- Ordered physical identity operands.
int tb_symbol_order_identity(TbSymbolRecordId_t left, TbSymbolRecordId_t right)
{
    uint64_t a[] = {
        left.content_id,
        left.kind,
        left.section_index,
        left.unit_offset,
        left.record_offset
    };
    uint64_t b[] = {
        right.content_id,
        right.kind,
        right.section_index,
        right.unit_offset,
        right.record_offset
    };
    for (unsigned i = 0; i < 5; ++i) {
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    }

    return 0;
}


static TbSymbolIndexText_t display(const TbSymbolIndexRecord_t *record)
{
    if (record->fields[TB_SYMBOL_INDEX_QUALIFIED].available)
        return record->fields[TB_SYMBOL_INDEX_QUALIFIED];
    if (record->fields[TB_SYMBOL_INDEX_NAME].available)
        return record->fields[TB_SYMBOL_INDEX_NAME];

    return record->fields[TB_SYMBOL_INDEX_LINKAGE];
}


static int compare_coordinate(uint64_t left, uint64_t right, bool has_left, bool has_right)
{
    if (has_left != has_right)
        return has_left ? -1 : 1;

    return left == right ? 0 : left < right ? -1 : 1;
}


bool tb_symbol_order_step(TbSymbolOrder_t *state, const TbSymbolIndexRecord_t *a,
                          const TbSymbolIndexRecord_t *b, size_t allowance, int *order)
{
    if (state->field < 2) {
        TbSymbolIndexText_t x = display(a);
        TbSymbolIndexText_t y = display(b);
        if (state->field) {
            size_t left_count  = a->source_count                                    ? a->source_count
                                 : a->fields[TB_SYMBOL_INDEX_SOURCE_PATH].available ? 1
                                                                                    : 0;
            size_t right_count = b->source_count                                    ? b->source_count
                                 : b->fields[TB_SYMBOL_INDEX_SOURCE_PATH].available ? 1
                                                                                    : 0;
            if (state->source >= left_count || state->source >= right_count) {
                if (left_count != right_count) {
                    *order = !left_count ? 1 : !right_count ? -1 : left_count < right_count ? -1 : 1;
                    return true;
                }
                ++state->field;
                return false;
            }
            x = a->source_count ? a->sources[state->source].path : a->fields[TB_SYMBOL_INDEX_SOURCE_PATH];
            y = b->source_count ? b->sources[state->source].path : b->fields[TB_SYMBOL_INDEX_SOURCE_PATH];
        }
        if (x.available != y.available) {
            *order = x.available ? -1 : 1;
            return true;
        }
        size_t common = x.text.bytes < y.text.bytes ? x.text.bytes : y.text.bytes;
        size_t count  = common - state->offset;
        if (count > allowance / 2)
            count = allowance / 2;
        if (count) {
            int value = memcmp(x.text.data + state->offset, y.text.data + state->offset, count);
            if (value) {
                *order = value < 0 ? -1 : 1;
                return true;
            }
        }
        state->offset += count;
        if (state->offset < common)
            return false;
        if (x.text.bytes != y.text.bytes) {
            *order = x.text.bytes < y.text.bytes ? -1 : 1;
            return true;
        }
        if (state->field)
            ++state->source;
        else
            ++state->field;
        state->offset = 0;
        return false;
    }

    *order = compare_coordinate(a->line, b->line, a->has_line, b->has_line);
    if (!*order)
        *order = compare_coordinate(a->column, b->column, a->has_column, b->has_column);
    if (!*order && a->kind != b->kind)
        *order = a->kind < b->kind ? -1 : 1;
    if (!*order)
        *order = tb_symbol_order_identity(a->identity, b->identity);

    return true;
}
