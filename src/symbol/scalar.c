#include "symbol/scalar.h"

#include <stdio.h>
#include <string.h>

static uint64_t mask(unsigned bytes)
{
    switch (bytes) {
    case 1:
        return UINT8_MAX;
    case 2:
        return UINT16_MAX;
    case 4:
        return UINT32_MAX;
    case 8:
        return UINT64_MAX;
    default:
        return 0;
    }
}


bool tb_symbol_scalar_schema(const TbSymbolScalarSchema_t *schema)
{
    if (!schema || schema->kind <= TB_SYMBOL_SCALAR_NONE || schema->kind > TB_SYMBOL_SCALAR_BINARY64 ||
        (schema->byte_order != TB_SYMBOL_LITTLE_ENDIAN && schema->byte_order != TB_SYMBOL_BIG_ENDIAN) ||
        (schema->bytes != 1 && schema->bytes != 2 && schema->bytes != 4 && schema->bytes != 8) ||
        schema->enumerators > TB_SYMBOL_SCALAR_ENUMS ||
        (schema->kind != TB_SYMBOL_SCALAR_ENUM && (schema->enumerators || schema->enum_signed)) ||
        (schema->kind == TB_SYMBOL_SCALAR_BINARY32 && schema->bytes != 4) ||
        (schema->kind == TB_SYMBOL_SCALAR_BINARY64 && schema->bytes != 8))
        return false;

    for (size_t i = 0; i < schema->enumerators; ++i) {
        if (!schema->values[i].name[0] ||
            strnlen(schema->values[i].name, TB_SYMBOL_SCALAR_NAME) == TB_SYMBOL_SCALAR_NAME ||
            schema->values[i].bits > mask(schema->bytes))
            return false;
        for (size_t j = 0; j < i; ++j) {
            if (!strcmp(schema->values[i].name, schema->values[j].name) &&
                schema->values[i].bits != schema->values[j].bits)
                return false;
        }
    }

    return true;
}


bool tb_symbol_scalar_bits(const TbSymbolScalarSchema_t *schema, const unsigned char *bytes,
                            size_t count, uint64_t *bits)
{
    if (!tb_symbol_scalar_schema(schema) || !bytes || !bits || count != schema->bytes)
        return false;

    uint64_t value = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t index = schema->byte_order == TB_SYMBOL_LITTLE_ENDIAN ? i : count - 1 - i;
        value |= (uint64_t)bytes[index] << (unsigned)(i * 8);
    }
    *bits = value;

    return true;
}


static bool numeric(const char *input, bool is_signed, unsigned bytes, uint64_t *value)
{
    if (bytes != 1 && bytes != 2 && bytes != 4 && bytes != 8)
        return false;

    bool negative = *input == '-';
    if (*input == '-' || *input == '+')
        ++input;
    if (negative && !is_signed)
        return false;

    unsigned base = 10;
    if (input[0] == '0' && (input[1] == 'x' || input[1] == 'X')) {
        base = 16;
        input += 2;
    } else if (input[0] == '0' && (input[1] == 'b' || input[1] == 'B')) {
        base = 2;
        input += 2;
    } else if (input[0] == '0' && (input[1] == 'o' || input[1] == 'O')) {
        base = 8;
        input += 2;
    }
    if (!*input)
        return false;

    uint64_t limit = is_signed ? (UINT64_C(1) << (bytes * 8 - 1)) - (negative ? 0 : 1) : mask(bytes);
    uint64_t result = 0;
    for (; *input; ++input) {
        unsigned digit = *input >= '0' && *input <= '9' ? (unsigned)(*input - '0')
                         : *input >= 'a' && *input <= 'f' ? (unsigned)(*input - 'a') + 10
                         : *input >= 'A' && *input <= 'F' ? (unsigned)(*input - 'A') + 10 : 16;
        if (digit >= base || digit > limit || result > (limit - digit) / base)
            return false;
        result = result * base + digit;
    }
    *value = negative ? (UINT64_C(0) - result) & mask(bytes) : result;

    return true;
}


bool tb_symbol_scalar_encode(const TbSymbolScalarSchema_t *schema, const char *input,
                              unsigned char output[TB_SYMBOL_SCALAR_BYTES])
{
    if (!tb_symbol_scalar_schema(schema) || !input || !output || !*input ||
        strnlen(input, TB_SYMBOL_SCALAR_INPUT) == TB_SYMBOL_SCALAR_INPUT)
        return false;

    uint64_t bits = 0;
    bool     found = false;
    if (schema->kind == TB_SYMBOL_SCALAR_ENUM) {
        for (size_t i = 0; i < schema->enumerators; ++i) {
            if (!strcmp(input, schema->values[i].name)) {
                bits  = schema->values[i].bits;
                found = true;
                break;
            }
        }
    }
    if (!found) {
        if (schema->kind == TB_SYMBOL_SCALAR_BINARY32 || schema->kind == TB_SYMBOL_SCALAR_BINARY64) {
            if (!tb_symbol_scalar_decimal_parse(input, schema->bytes * 8, &bits))
                return false;
        } else if (schema->kind == TB_SYMBOL_SCALAR_BOOLEAN &&
                   (!strcmp(input, "true") || !strcmp(input, "false"))) {
            bits = !strcmp(input, "true");
        } else if (!numeric(input, schema->kind == TB_SYMBOL_SCALAR_SIGNED ||
                                      (schema->kind == TB_SYMBOL_SCALAR_ENUM && schema->enum_signed),
                             schema->bytes, &bits) ||
                   (schema->kind == TB_SYMBOL_SCALAR_BOOLEAN && bits > 1)) {
            return false;
        }
    }
    unsigned char candidate[TB_SYMBOL_SCALAR_BYTES] = {0};
    for (unsigned i = 0; i < schema->bytes; ++i) {
        unsigned index = schema->byte_order == TB_SYMBOL_LITTLE_ENDIAN ? i : schema->bytes - 1 - i;
        candidate[index] = (unsigned char)(bits >> (i * 8));
    }
    memcpy(output, candidate, sizeof(candidate));

    return true;
}


bool tb_symbol_scalar_format(const TbSymbolScalarSchema_t *schema, const unsigned char *bytes,
                              size_t count, unsigned base, char *output, size_t capacity)
{
    uint64_t bits;
    if (!output || !capacity || (base && base != 2 && base != 8 && base != 10 && base != 16) ||
        !tb_symbol_scalar_bits(schema, bytes, count, &bits))
        return false;

    unsigned width = schema->bytes * 8;
    if (width != 8 && width != 16 && width != 32 && width != 64)
        return false;
    char candidate[1024];
    if (!base && (schema->kind == TB_SYMBOL_SCALAR_BINARY32 || schema->kind == TB_SYMBOL_SCALAR_BINARY64)) {
        if (!tb_symbol_scalar_decimal_format(bits, schema->bytes * 8, candidate, sizeof(candidate)))
            return false;
    } else if (!base && schema->kind == TB_SYMBOL_SCALAR_BOOLEAN) {
        if (bits <= 1)
            (void)snprintf(candidate, sizeof(candidate), "%s", bits ? "true" : "false");
        else
            (void)snprintf(candidate, sizeof(candidate), "noncanonical bool (bits 0x%llx)",
                           (unsigned long long)bits);
    } else {
        bool negative = (schema->kind == TB_SYMBOL_SCALAR_SIGNED ||
                         (schema->kind == TB_SYMBOL_SCALAR_ENUM && schema->enum_signed)) &&
                        (bits & (UINT64_C(1) << (width - 1)));
        if (!base || base == 10) {
            if (!base && schema->kind == TB_SYMBOL_SCALAR_POINTER)
                (void)snprintf(candidate, sizeof(candidate), "0x%0*llx", (int)(schema->bytes * 2),
                               (unsigned long long)bits);
            else
                (void)snprintf(candidate, sizeof(candidate), "%s%llu", negative ? "-" : "",
                               (unsigned long long)(negative
                                   ? (UINT64_C(0) - bits) & mask(schema->bytes) : bits));
        } else {
            char reversed[65];
            size_t length = 0;
            uint64_t value = bits;
            do {
                reversed[length++] = "0123456789abcdef"[value % base];
                value /= base;
            } while (value);
            size_t at = 0;
            candidate[at++] = '0';
            candidate[at++] = (char)(base == 16 ? 'x' : base == 8 ? 'o' : 'b');
            while (length)
                candidate[at++] = reversed[--length];
            candidate[at] = 0;
        }
        if (!base && schema->kind == TB_SYMBOL_SCALAR_ENUM) {
            const char *name = NULL;
            for (size_t i = 0; i < schema->enumerators; ++i) {
                if (schema->values[i].bits == bits) {
                    name = schema->values[i].name;
                    break;
                }
            }
            char number[32];
            (void)snprintf(number, sizeof(number), "%.31s", candidate);
            if (name) {
                char escaped[TB_SYMBOL_SCALAR_NAME * 4 + 1];
                size_t at = 0;
                for (size_t i = 0; name[i]; ++i) {
                    unsigned char byte = (unsigned char)name[i];
                    if (byte >= 32 && byte < 127 && byte != '\\') {
                        escaped[at++] = (char)byte;
                    } else {
                        escaped[at++] = '\\';
                        escaped[at++] = 'x';
                        escaped[at++] = "0123456789abcdef"[byte >> 4U];
                        escaped[at++] = "0123456789abcdef"[byte & 15U];
                    }
                }
                escaped[at] = 0;
                (void)snprintf(candidate, sizeof(candidate), "%s (%s)", escaped, number);
            } else
                (void)snprintf(candidate, sizeof(candidate), "%s (unnamed; storage-representable)", number);
        }
    }
    size_t length = strlen(candidate);
    if (length >= capacity)
        return false;
    memcpy(output, candidate, length + 1);

    return true;
}
