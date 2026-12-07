#include "symbol/scalar.h"
#include "../support/check.h"

#include <fenv.h>
#include <stdio.h>
#include <string.h>

static void decimal(const char *input, unsigned width, uint64_t expected)
{
    uint64_t bits = UINT64_MAX;
    CHECK(tb_symbol_scalar_decimal_parse(input, width, &bits));
    CHECK(bits == expected);
}


static void roundtrip(uint64_t bits, unsigned width)
{
    char text[128];
    uint64_t decoded;
    CHECK(tb_symbol_scalar_decimal_format(bits, width, text, sizeof(text)));
    CHECK(tb_symbol_scalar_decimal_parse(text, width, &decoded));
    CHECK(bits == decoded);
}


int main(void)
{
    decimal("1.000000059604644775390625", 32, UINT64_C(0x3f800000));
    decimal("1.000000059604644775390626", 32, UINT64_C(0x3f800001));
    decimal("1.000000178813934326171875", 32, UINT64_C(0x3f800002));
    decimal("1.00000000000000011102230246251565404236316680908203125", 64,
            UINT64_C(0x3ff0000000000000));
    decimal("1.00000000000000011102230246251565404236316680908203126", 64,
            UINT64_C(0x3ff0000000000001));
    decimal("1.4012984643248170709237295832899161312802619418765e-45", 32, 1);
    decimal("4.9406564584124654e-324", 64, 1);
    decimal("0.1", 32, UINT64_C(0x3dcccccd));
    decimal("0.1", 64, UINT64_C(0x3fb999999999999a));
    decimal("3.40282346638528859811704183484516925440e38", 32, UINT64_C(0x7f7fffff));
    decimal("2.4703282292062327e-324", 64, 0);
    decimal("2.4703282292062328e-324", 64, 1);
    decimal("-0", 32, UINT64_C(0x80000000));
    decimal("-1e-1000", 64, UINT64_C(0x8000000000000000));
    decimal("inf", 32, UINT64_C(0x7f800000));
    decimal("-nan", 64, UINT64_C(0xfff8000000000000));
    const char *invalid[] = {"", ".", "1e", "1e+", "1x", "1.2.3", " 1", "1 ", "3.402824e38",
                            "1.7976931348623159e308", "nan(42)", "1e10000000"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        uint64_t old = 42;
        CHECK(!tb_symbol_scalar_decimal_parse(invalid[i], i == 8 ? 32 : 64, &old));
        CHECK(old == 42);
    }

    uint64_t state = UINT64_C(0x5e13123456789abc);
    for (unsigned i = 0; i < 4096; ++i) {
        state = state * UINT64_C(6364136223846793005) + 1;
        if (((state >> 52U) & 0x7ffU) != 0x7ffU)
            roundtrip(state, 64);
        uint32_t single = (uint32_t)state;
        if (((single >> 23U) & 0xffU) != 0xffU)
            roundtrip(single, 32);
    }
    for (int mode = 0; mode < 3; ++mode) {
        CHECK(fesetround(mode == 0 ? FE_UPWARD : mode == 1 ? FE_DOWNWARD : FE_TONEAREST) == 0);
        decimal("1.000000059604644775390625", 32, UINT64_C(0x3f800000));
        roundtrip(UINT64_C(0x3fd5555555555555), 64);
    }

    TbSymbolScalarSchema_t schema = {
        .kind       = TB_SYMBOL_SCALAR_SIGNED,
        .byte_order = TB_SYMBOL_BIG_ENDIAN,
        .bytes      = 8
    };
    unsigned char raw[8];
    CHECK(tb_symbol_scalar_encode(&schema, "-9223372036854775808", raw));
    CHECK(raw[0] == 0x80 && raw[7] == 0);
    char display[256];
    CHECK(tb_symbol_scalar_format(&schema, raw, 8, 0, display, sizeof(display)));
    CHECK(!strcmp(display, "-9223372036854775808"));
    memset(raw, 0x5a, sizeof(raw));
    CHECK(!tb_symbol_scalar_encode(&schema, "9223372036854775808", raw));
    for (size_t i = 0; i < sizeof(raw); ++i)
        CHECK(raw[i] == 0x5a);
    schema.kind = TB_SYMBOL_SCALAR_UNSIGNED;
    CHECK(tb_symbol_scalar_encode(&schema, "18446744073709551615", raw));
    CHECK(!tb_symbol_scalar_encode(&schema, "18446744073709551616", raw));
    CHECK(!tb_symbol_scalar_encode(&schema, "-1", raw));

    schema.kind  = TB_SYMBOL_SCALAR_ENUM;
    schema.bytes = 1;
    schema.enum_signed = true;
    schema.enumerators = 2;
    schema.values[0] = (TbSymbolScalarEnumerator_t) {
        .bits = 255,
        .name = "minus_one"
    };
    schema.values[1] = (TbSymbolScalarEnumerator_t) {
        .bits = 2,
        .name = "two"
    };
    CHECK(tb_symbol_scalar_encode(&schema, "minus_one", raw) && raw[0] == 255);
    CHECK(tb_symbol_scalar_encode(&schema, "3", raw));
    CHECK(tb_symbol_scalar_format(&schema, raw, 1, 0, display, sizeof(display)));
    CHECK(strstr(display, "unnamed") && strstr(display, "storage-representable"));
    CHECK(!tb_symbol_scalar_encode(&schema, "128", raw));

    memset(schema.values[0].name, '\n', TB_SYMBOL_SCALAR_NAME - 1);
    schema.values[0].name[TB_SYMBOL_SCALAR_NAME - 1] = 0;
    schema.enumerators = 1;
    raw[0] = 255;
    char complete[1024];
    CHECK(tb_symbol_scalar_format(&schema, raw, 1, 0, complete, sizeof(complete)));
    CHECK(strlen(complete) > 500 && !strncmp(complete, "\\x0a\\x0a", 8));
    CHECK(strstr(complete, "(-1)"));
    char short_output[8] = "retain";
    CHECK(!tb_symbol_scalar_format(&schema, raw, 1, 0, short_output, sizeof(short_output)));
    CHECK(!strcmp(short_output, "retain"));

    schema = (TbSymbolScalarSchema_t) {
        .kind       = TB_SYMBOL_SCALAR_BOOLEAN,
        .byte_order = TB_SYMBOL_LITTLE_ENDIAN,
        .bytes      = 1
    };
    CHECK(tb_symbol_scalar_encode(&schema, "true", raw) && raw[0] == 1);
    CHECK(!tb_symbol_scalar_encode(&schema, "2", raw));
    raw[0] = 2;
    CHECK(tb_symbol_scalar_format(&schema, raw, 1, 0, display, sizeof(display)));
    CHECK(strstr(display, "noncanonical"));
    schema.kind  = TB_SYMBOL_SCALAR_BINARY32;
    schema.bytes = 4;
    raw[0] = 0x23; raw[1] = 1; raw[2] = 0x80; raw[3] = 0x7f;
    CHECK(tb_symbol_scalar_format(&schema, raw, 4, 0, display, sizeof(display)));
    CHECK(strstr(display, "signaling NaN") && strstr(display, "7f800123"));
    CHECK(raw[0] == 0x23 && raw[1] == 1 && raw[2] == 0x80 && raw[3] == 0x7f);
    puts("PASS native scalar storage, enum values, IEEE rounding, exceptional bits and local formatting");
    return 0;
}
