#include "symbol/location.h"
#include "symbol/record_prepare.h"
#include "symbol/protocol.h"
#include "../support/check.h"

#include <elf.h>
#include <stdio.h>
#include <string.h>

static void expressions(void)
{
    const unsigned widths[] = {1, 2, 4, 8};
    for (unsigned order = 0; order < 2; ++order) {
        for (unsigned w = 0; w < 4; ++w) {
            unsigned width = widths[w];
            TbSymbolLocationEncoding_t encoding = {
                .address_bytes = width,
                .byte_order    = order ? TB_SYMBOL_BIG_ENDIAN : TB_SYMBOL_LITTLE_ENDIAN
            };
            unsigned char bytes[11] = {0x03};
            bytes[encoding.byte_order == TB_SYMBOL_LITTLE_ENDIAN ? 1 : width] = 0x37;
            TbSymbolLocationExpression_t expression;
            CHECK(tb_symbol_location_expression(bytes, width + 1, encoding, &expression) ==
                  TB_SYMBOL_LOCATION_COMPLETE);
            CHECK(expression.kind == TB_SYMBOL_LOCATION_ADDRESS && expression.value == 0x37);

            uint64_t address = UINT64_MAX;
            CHECK(tb_symbol_location_address(expression, (TbSymbolCodeView_t) {0}, NULL, &address) ==
                  TB_SYMBOL_LOCATION_COMPLETE && address == 0x37);
            TbSymbolLocationExpression_t prior = expression;
            CHECK(tb_symbol_location_expression(bytes, width, encoding, &expression) ==
                  TB_SYMBOL_LOCATION_MALFORMED);
            CHECK(memcmp(&prior, &expression, sizeof(prior)) == 0);
            CHECK(tb_symbol_location_expression(bytes, width + 2, encoding, &expression) ==
                  TB_SYMBOL_LOCATION_UNSUPPORTED);
            bytes[0] = 0xa2; /* constx is a value, not storage. */
            CHECK(tb_symbol_location_expression(bytes, width + 1, encoding, &expression) ==
                  TB_SYMBOL_LOCATION_UNSUPPORTED);
            CHECK(tb_symbol_location_expression(NULL, 0, encoding, &expression) == TB_SYMBOL_LOCATION_ABSENT);

            const unsigned char indexed[] = {0xa1, 0x81, 0x01};
            CHECK(tb_symbol_location_expression(indexed, sizeof(indexed), encoding, &expression) ==
                  TB_SYMBOL_LOCATION_COMPLETE && expression.value == 129);
            TbSymbolCodeView_t root = {
                .unit = {
                    .address_bytes = (uint8_t)width
                }
            };
            CHECK(tb_symbol_location_address(expression, root, NULL, &address) ==
                  TB_SYMBOL_LOCATION_DEPENDENCY);
            CHECK(tb_symbol_location_expression(indexed, 2, encoding, &expression) ==
                  TB_SYMBOL_LOCATION_MALFORMED);
        }
    }

    const unsigned char overflow[] = {0xa1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x02};
    TbSymbolLocationExpression_t expression;
    CHECK(tb_symbol_location_expression(overflow, sizeof(overflow), (TbSymbolLocationEncoding_t) {
        .address_bytes = 8,
        .byte_order    = TB_SYMBOL_LITTLE_ENDIAN
    }, &expression) == TB_SYMBOL_LOCATION_MALFORMED);
}


static void elf_storage(void)
{
    TbSymbolElfLocationRequest_t request = {
        .record = {
            .content_id    = 1,
            .kind          = TB_SYMBOL_RECORD_SYMTAB,
            .section_index = 3,
            .record_offset = 24
        },
        .entry = {
            .raw = {
                .info  = STT_OBJECT,
                .value = 0x1020,
                .bytes = 4
            },
            .record_offset = 24,
            .reference     = TB_SYMBOL_ELF_REF_ORDINARY,
            .section_index = 5
        },
        .section = {
            .type    = SHT_NOBITS,
            .flags   = SHF_ALLOC | SHF_WRITE,
            .address = 0x1000,
            .bytes   = 0x40
        },
        .table_section   = 3,
        .storage_section = 5,
        .object_type   = ET_DYN,
        .address_bytes = 8
    };
    TbSymbolElfLocation_t location;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_COMPLETE);
    CHECK(location.section == 5 && location.address == 0x1020 && location.bytes == 4 && !location.code);
    TbSymbolElfLocation_t prior = location;
    request.entry.raw.bytes = 0x21;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_MALFORMED);
    CHECK(memcmp(&prior, &location, sizeof(prior)) == 0);
    request.entry.raw.bytes = 4;
    request.section.flags |= SHF_TLS;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_UNSUPPORTED);
    request.section.flags &= ~(uint64_t)SHF_TLS;
    request.entry.raw.info = STT_TLS;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_UNSUPPORTED);
    request.entry.raw.info = STT_OBJECT;
    request.entry.reference = TB_SYMBOL_ELF_REF_ABSOLUTE;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_UNSUPPORTED);
    request.entry.reference = TB_SYMBOL_ELF_REF_ORDINARY;
    request.object_type = ET_REL;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_UNSUPPORTED);
    request.object_type = ET_EXEC;
    request.entry.raw.info = STT_FUNC;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_UNSUPPORTED);
    request.section.type = SHT_PROGBITS;
    request.section.flags |= SHF_EXECINSTR;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_COMPLETE && location.code);
    ++request.record.record_offset;
    CHECK(tb_symbol_location_elf(request, &location) == TB_SYMBOL_LOCATION_INVALID);
}


static void receipts(void)
{
    TbSymbolRecordPreparation_t original = {
        .capture = {
            .context          = 1,
            .revision         = 2,
            .content          = 3,
            .content_revision = 4,
            .slot             = 5,
            .backing = {
                .key = {
                    .device = 6,
                    .inode  = 7
                },
                .bytes = 128
            }
        },
        .location = {
            .record = {
                .content_id    = 3,
                .kind          = TB_SYMBOL_RECORD_DIE,
                .section_index = 1,
                .record_offset = 1
            },
            .kind    = TB_SYMBOL_PREPARE_DATA,
            .section = 2,
            .address = 0x1020
        },
        .metadata_bytes  = 64,
        .address_section = UINT64_MAX
    };
    unsigned char packet[TB_SYMBOL_PREPARATION_BYTES];
    CHECK(tb_symbol_record_preparation_encode(original, packet, sizeof(packet)));
    TbSymbolRecordPreparation_t decoded;
    CHECK(tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
        .data  = packet,
        .bytes = sizeof(packet)
    }, &decoded));
    CHECK(decoded.location.address == 0x1020 && !decoded.indexed && decoded.capture.context == 1);
    TbSymbolRecordPreparation_t before = decoded;
    for (size_t length = 0; length < sizeof(packet); ++length) {
        CHECK(!tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
            .data  = packet,
            .bytes = length
        }, &decoded));
    }
    CHECK(memcmp(&before, &decoded, sizeof(before)) == 0);
    packet[0] ^= 1;
    CHECK(!tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
        .data  = packet,
        .bytes = sizeof(packet)
    }, &decoded));
    packet[0] ^= 1;

    original.indexed = true;
    original.address_section = 3;
    original.address_offset = 8;
    original.address_section_bytes = 16;
    original.address_bytes = 8;
    CHECK(tb_symbol_record_preparation_encode(original, packet, sizeof(packet)));
    CHECK(tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
        .data  = packet,
        .bytes = sizeof(packet)
    }, &decoded));
    CHECK(decoded.indexed && decoded.address_section == 3 && decoded.address_offset == 8 &&
          decoded.address_bytes == 8 && decoded.address_section_bytes == 16);
    tb_symbol_protocol_put(packet + 23 * 8, 3, 8);
    CHECK(!tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
        .data  = packet,
        .bytes = sizeof(packet)
    }, &decoded));
    original.location.bytes = 4;
    TbSymbolScalarDescription_t scalar = {
        .schema = {
            .kind        = TB_SYMBOL_SCALAR_ENUM,
            .byte_order  = TB_SYMBOL_LITTLE_ENDIAN,
            .bytes       = 4,
            .enum_signed = true,
            .enumerators = 1,
            .values      = {
                {
                    .bits = UINT32_MAX,
                    .name = "negative"
                }
            }
        },
        .count = 2
    };
    scalar.records[0] = original.location.record;
    scalar.records[1] = original.location.record;
    scalar.records[1].record_offset = 2;
    scalar.section_bytes[0] = scalar.section_bytes[1] = 64;
    unsigned char full[TB_SYMBOL_SCALAR_PREPARATION_BYTES];
    CHECK(tb_symbol_scalar_preparation_encode(original, &scalar, full, sizeof(full)));
    TbSymbolScalarDescription_t schema;
    CHECK(tb_symbol_scalar_preparation_decode((TbSymbolMatchText_t) {
        .data = full,
        .bytes = sizeof(full)
    }, &decoded, &schema));
    CHECK(schema.count == 2 && schema.schema.kind == TB_SYMBOL_SCALAR_ENUM &&
          schema.schema.values[0].bits == UINT32_MAX && !strcmp(schema.schema.values[0].name, "negative"));
    TbSymbolScalarDescription_t old_schema = schema;
    before = decoded;
    for (size_t length = 0; length < sizeof(full); ++length) {
        CHECK(!tb_symbol_scalar_preparation_decode((TbSymbolMatchText_t) {
            .data = full,
            .bytes = length
        }, &decoded, &schema));
    }
    CHECK(memcmp(&before, &decoded, sizeof(before)) == 0 &&
          memcmp(&old_schema, &schema, sizeof(schema)) == 0);
    full[TB_SYMBOL_PREPARATION_BYTES + 56 + 2 * 48] = 1;
    CHECK(!tb_symbol_scalar_preparation_decode((TbSymbolMatchText_t) {
        .data = full,
        .bytes = sizeof(full)
    }, &decoded, &schema));
    full[TB_SYMBOL_PREPARATION_BYTES + 56 + 2 * 48] = 0;
    full[TB_SYMBOL_PREPARATION_BYTES + 56 + TB_SYMBOL_SCALAR_TYPES * 48 + 8 + 20] = 'x';
    CHECK(!tb_symbol_scalar_preparation_decode((TbSymbolMatchText_t) {
        .data = full,
        .bytes = sizeof(full)
    }, &decoded, &schema));
    original.address_offset = 9;
    CHECK(!tb_symbol_record_preparation_encode(original, packet, sizeof(packet)));
    original.address_offset = 8;
    original.location.record.kind = TB_SYMBOL_RECORD_SYMTAB;
    CHECK(!tb_symbol_record_preparation_encode(original, packet, sizeof(packet)));
}


int main(void)
{
    receipts();
    expressions();
    elf_storage();
    puts("PASS exact native data-location forms and ordinary ELF storage boundaries");
    return 0;
}
