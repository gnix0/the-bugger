#include "symbol/scalar.h"

#include <stdio.h>
#include <string.h>

enum { DECIMAL_LIMBS = 128 };

typedef struct {
    uint32_t words[DECIMAL_LIMBS];
    size_t   count;
} DecimalInteger_t;

typedef struct {
    DecimalInteger_t numerator;
    DecimalInteger_t denominator;
    bool             tiny;
} DecimalRatio_t;

static DecimalInteger_t integer(uint64_t value)
{
    DecimalInteger_t result = {0};
    result.words[0] = (uint32_t)value;
    result.words[1] = (uint32_t)(value >> 32U);
    result.count    = result.words[1] ? 2 : value ? 1 : 0;

    return result;
}


static void trim(DecimalInteger_t *value)
{
    while (value->count && !value->words[value->count - 1])
        --value->count;
}


static int compare(const DecimalInteger_t *left, const DecimalInteger_t *right)
{
    if (left->count != right->count)
        return left->count > right->count ? 1 : -1;

    for (size_t i = left->count; i; --i) {
        if (left->words[i - 1] != right->words[i - 1])
            return left->words[i - 1] > right->words[i - 1] ? 1 : -1;
    }

    return 0;
}


static bool multiply(DecimalInteger_t *value, unsigned factor)
{
    uint64_t carry = 0;
    for (size_t i = 0; i < value->count; ++i) {
        uint64_t next = (uint64_t)value->words[i] * factor + carry;
        value->words[i] = (uint32_t)next;
        carry          = next >> 32U;
    }
    if (carry) {
        if (value->count == DECIMAL_LIMBS)
            return false;
        value->words[value->count++] = (uint32_t)carry;
    }

    return true;
}


static bool append_digit(DecimalInteger_t *value, unsigned digit)
{
    if (digit > 9 || !multiply(value, 10))
        return false;
    uint64_t carry = digit;
    for (size_t i = 0; carry && i < value->count; ++i) {
        uint64_t next = (uint64_t)value->words[i] + carry;
        value->words[i] = (uint32_t)next;
        carry = next >> 32U;
    }
    if (carry) {
        if (value->count == DECIMAL_LIMBS)
            return false;
        value->words[value->count++] = (uint32_t)carry;
    }

    return true;
}


static bool shift(DecimalInteger_t *value, unsigned bits)
{
    for (unsigned i = 0; i < bits; ++i) {
        if (!multiply(value, 2))
            return false;
    }

    return true;
}


static unsigned width(const DecimalInteger_t *value)
{
    if (!value->count)
        return 0;

    unsigned bits = (unsigned)(value->count - 1) * 32;
    for (uint32_t word = value->words[value->count - 1]; word; word >>= 1U)
        ++bits;

    return bits;
}


static void subtract(DecimalInteger_t *value, const DecimalInteger_t *other)
{
    uint64_t borrow = 0;
    for (size_t i = 0; i < value->count; ++i) {
        uint64_t a = value->words[i];
        uint64_t b = (i < other->count ? other->words[i] : 0) + borrow;
        value->words[i] = (uint32_t)(a - b);
        borrow         = a < b;
    }
    trim(value);
}


static bool rounded(DecimalRatio_t ratio, uint64_t *result)
{
    DecimalInteger_t numerator = ratio.numerator;
    DecimalInteger_t denominator = ratio.denominator;
    if (!denominator.count)
        return false;

    int      difference = (int)width(&numerator) - (int)width(&denominator);
    uint64_t quotient   = 0;
    if (difference > 63)
        return false;

    for (int i = difference; i >= 0; --i) {
        DecimalInteger_t scaled = denominator;
        if (!shift(&scaled, (unsigned)i))
            return false;
        if (compare(&numerator, &scaled) >= 0) {
            subtract(&numerator, &scaled);
            quotient |= UINT64_C(1) << (unsigned)i;
        }
    }
    if (!multiply(&numerator, 2))
        return false;

    int order = compare(&numerator, &denominator);
    if (order > 0 || (order == 0 && (quotient & 1U))) {
        if (quotient == UINT64_MAX)
            return false;
        ++quotient;
    }
    *result = quotient;

    return true;
}


static bool decimal_ratio(const char *input, DecimalRatio_t *ratio)
{
    DecimalInteger_t n = {0};
    int              fractional = 0;
    int              digits = 0;
    int              significant = 0;
    int              exponent = 0;
    bool             point = false;
    const char      *cursor = input;
    for (; *cursor; ++cursor) {
        if (*cursor == '.' && !point) {
            point = true;
            continue;
        }
        if (*cursor < '0' || *cursor > '9')
            break;
        ++digits;
        fractional += point;
        if (*cursor != '0' || significant)
            ++significant;
        if (!append_digit(&n, (unsigned)(*cursor - '0')))
            return false;
    }
    if (!digits)
        return false;
    if (*cursor == 'e' || *cursor == 'E') {
        ++cursor;
        bool negative = *cursor == '-';
        if (*cursor == '-' || *cursor == '+')
            ++cursor;
        if (*cursor < '0' || *cursor > '9')
            return false;
        while (*cursor >= '0' && *cursor <= '9') {
            if (exponent > 10000)
                return false;
            exponent = exponent * 10 + *cursor++ - '0';
        }
        if (negative)
            exponent = -exponent;
    }
    if (*cursor)
        return false;

    exponent -= fractional;
    int magnitude = significant + exponent;
    if (n.count && magnitude > 310)
        return false;
    bool tiny = n.count && magnitude < -400;
    DecimalInteger_t d = integer(1);
    if (!tiny && n.count) {
        for (int i = 0; i < exponent; ++i) {
            if (!multiply(&n, 10))
                return false;
        }
        for (int i = 0; i > exponent; --i) {
            if (!multiply(&d, 10))
                return false;
        }
    }
    *ratio = (DecimalRatio_t) {
        .numerator   = n,
        .denominator = d,
        .tiny        = tiny
    };

    return true;
}


bool tb_symbol_scalar_decimal_parse(const char *input, unsigned bits, uint64_t *value)
{
    if (!input || !value || (bits != 32 && bits != 64) ||
        !*input || strnlen(input, TB_SYMBOL_SCALAR_INPUT) == TB_SYMBOL_SCALAR_INPUT)
        return false;

    bool negative = *input == '-';
    if (*input == '-' || *input == '+')
        ++input;
    unsigned fraction = bits == 32 ? 23 : 52;
    unsigned exponent_bits = bits == 32 ? 8 : 11;
    uint64_t sign = negative ? UINT64_C(1) << (bits - 1) : 0;
    uint64_t infinity = ((UINT64_C(1) << exponent_bits) - 1) << fraction;
    if (!strcmp(input, "inf") || !strcmp(input, "infinity") || !strcmp(input, "nan")) {
        *value = sign | infinity | (!strcmp(input, "nan") ? UINT64_C(1) << (fraction - 1) : 0);
        return true;
    }

    DecimalRatio_t ratio;
    if (!decimal_ratio(input, &ratio))
        return false;
    DecimalInteger_t numerator = ratio.numerator;
    DecimalInteger_t denominator = ratio.denominator;
    if (!numerator.count || ratio.tiny) {
        *value = sign;
        return true;
    }

    int exponent = (int)width(&numerator) - (int)width(&denominator);
    DecimalInteger_t a = numerator;
    DecimalInteger_t b = denominator;
    if (exponent >= 0 ? !shift(&b, (unsigned)exponent) : !shift(&a, (unsigned)-exponent))
        return false;
    if (compare(&a, &b) < 0)
        --exponent;

    int bias = bits == 32 ? 127 : 1023;
    int minimum = 1 - bias;
    int scale = (int)fraction - (exponent < minimum ? minimum : exponent);
    if (scale >= 0 ? !shift(&numerator, (unsigned)scale)
                   : !shift(&denominator, (unsigned)-scale))
        return false;

    uint64_t significand;
    if (!rounded((DecimalRatio_t) {
        .numerator = numerator,
        .denominator = denominator
    }, &significand))
        return false;
    if (exponent < minimum) {
        *value = sign | significand;
        return true;
    }
    if (significand == UINT64_C(1) << (fraction + 1)) {
        significand >>= 1U;
        ++exponent;
    }
    if (exponent > bias)
        return false;

    *value = sign | ((uint64_t)(exponent + bias) << fraction) |
             (significand & ((UINT64_C(1) << fraction) - 1));

    return true;
}


bool tb_symbol_scalar_decimal_format(uint64_t value, unsigned bits, char *output, size_t capacity)
{
    if (!output || !capacity || (bits != 32 && bits != 64) || (bits == 32 && value > UINT32_MAX))
        return false;

    unsigned fraction = bits == 32 ? 23 : 52;
    unsigned exponent_bits = bits == 32 ? 8 : 11;
    uint64_t exponent_mask = (UINT64_C(1) << exponent_bits) - 1;
    uint64_t significand = value & ((UINT64_C(1) << fraction) - 1);
    unsigned encoded = (unsigned)((value >> fraction) & exponent_mask);
    const char *sign = value >> (bits - 1) ? "-" : "";
    char candidate[128];
    if (encoded == exponent_mask) {
        if (!significand)
            (void)snprintf(candidate, sizeof(candidate), "%sinf", sign);
        else
            (void)snprintf(candidate, sizeof(candidate), "%s%sNaN (bits 0x%0*llx)", sign,
                           significand & (UINT64_C(1) << (fraction - 1)) ? "quiet " : "signaling ",
                           (int)(bits / 4), (unsigned long long)value);
    } else if (!encoded && !significand) {
        (void)snprintf(candidate, sizeof(candidate), "%s0", sign);
    } else {
        int bias = bits == 32 ? 127 : 1023;
        int power = (encoded ? (int)encoded - bias : 1 - bias) - (int)fraction;
        if (encoded)
            significand |= UINT64_C(1) << fraction;
        DecimalInteger_t n = integer(significand);
        DecimalInteger_t d = integer(1);
        if (power >= 0 ? !shift(&n, (unsigned)power) : !shift(&d, (unsigned)-power))
            return false;

        int decimal_exponent = 0;
        DecimalInteger_t scale = d;
        if (compare(&n, &d) >= 0) {
            for (;;) {
                DecimalInteger_t next = scale;
                if (!multiply(&next, 10))
                    return false;
                if (compare(&n, &next) < 0)
                    break;
                scale = next;
                ++decimal_exponent;
            }
        } else {
            while (compare(&n, &d) < 0) {
                if (!multiply(&n, 10))
                    return false;
                --decimal_exponent;
            }
        }
        unsigned digits = bits == 32 ? 9 : 17;
        for (unsigned i = 1; i < digits; ++i) {
            if (!multiply(&n, 10))
                return false;
        }
        uint64_t decimal;
        if (!rounded((DecimalRatio_t) {
            .numerator = n,
            .denominator = scale
        }, &decimal))
            return false;
        uint64_t limit = bits == 32 ? UINT64_C(1000000000) : UINT64_C(100000000000000000);
        if (decimal == limit) {
            decimal /= 10;
            ++decimal_exponent;
        }
        char text[32];
        int written = snprintf(text, sizeof(text), "%llu", (unsigned long long)decimal);
        if (written <= 0 || (unsigned)written != digits)
            return false;
        while (written > 1 && text[written - 1] == '0')
            text[--written] = 0;
        if (written > 1)
            (void)snprintf(candidate, sizeof(candidate), "%s%c.%se%+d", sign, text[0], text + 1,
                           decimal_exponent);
        else
            (void)snprintf(candidate, sizeof(candidate), "%s%ce%+d", sign, text[0], decimal_exponent);
    }
    size_t length = strlen(candidate);
    if (length >= capacity)
        return false;
    memcpy(output, candidate, length + 1);

    return true;
}
