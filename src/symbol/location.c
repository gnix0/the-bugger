#include "symbol/location.h"

#include <elf.h>

static bool valid_encoding(TbSymbolLocationEncoding_t encoding)
{
    return (encoding.address_bytes == 1 || encoding.address_bytes == 2 || encoding.address_bytes == 4 ||
            encoding.address_bytes == 8) &&
           (encoding.byte_order == TB_SYMBOL_LITTLE_ENDIAN || encoding.byte_order == TB_SYMBOL_BIG_ENDIAN);
}


TbSymbolLocationStatus_e tb_symbol_location_expression(const void *bytes, size_t length,
                                                       TbSymbolLocationEncoding_t    encoding,
                                                       TbSymbolLocationExpression_t *expression)
{
    if (!expression || (length && !bytes))
        return TB_SYMBOL_LOCATION_INVALID;
    if (!valid_encoding(encoding))
        return TB_SYMBOL_LOCATION_UNSUPPORTED;
    if (!length)
        return TB_SYMBOL_LOCATION_ABSENT;

    const unsigned char *data = bytes;
    if (data[0] != 0x03 && data[0] != 0xa1)
        return TB_SYMBOL_LOCATION_UNSUPPORTED;
    if (length > 11)
        return TB_SYMBOL_LOCATION_UNSUPPORTED;

    TbSymbolReader_t reader;
    if (tb_symbol_reader_init(&reader, data + 1, length - 1, encoding.byte_order) != TB_SYMBOL_READ_OK)
        return TB_SYMBOL_LOCATION_INVALID;

    TbSymbolLocationExpression_t candidate = {
        .encoding = encoding,
        .kind     = data[0] == 0x03 ? TB_SYMBOL_LOCATION_ADDRESS : TB_SYMBOL_LOCATION_ADDRESS_INDEX
    };
    TbSymbolReadStatus_e         status =
        candidate.kind == TB_SYMBOL_LOCATION_ADDRESS
            ? tb_symbol_reader_uint(&reader, encoding.address_bytes, &candidate.value)
            : tb_symbol_reader_uleb(&reader, &candidate.value);
    if (status != TB_SYMBOL_READ_OK)
        return TB_SYMBOL_LOCATION_MALFORMED;
    if (reader.offset != reader.length)
        return TB_SYMBOL_LOCATION_UNSUPPORTED;

    *expression = candidate;

    return TB_SYMBOL_LOCATION_COMPLETE;
}


TbSymbolLocationStatus_e tb_symbol_location_address(TbSymbolLocationExpression_t    expression,
                                                    TbSymbolCodeView_t              root,
                                                    const TbSymbolTableValueView_t *entry, uint64_t *address)
{
    if (!address || !valid_encoding(expression.encoding))
        return TB_SYMBOL_LOCATION_INVALID;
    if (expression.kind == TB_SYMBOL_LOCATION_ADDRESS) {
        if (entry)
            return TB_SYMBOL_LOCATION_INVALID;
        if (expression.encoding.address_bytes < 8 &&
            expression.value >= (UINT64_C(1) << (expression.encoding.address_bytes * 8U)))
            return TB_SYMBOL_LOCATION_INVALID;

        *address = expression.value;
        return TB_SYMBOL_LOCATION_COMPLETE;
    }
    if (expression.kind != TB_SYMBOL_LOCATION_ADDRESS_INDEX)
        return TB_SYMBOL_LOCATION_INVALID;
    if (root.unit.address_bytes != expression.encoding.address_bytes)
        return TB_SYMBOL_LOCATION_INVALID;
    if (!entry)
        return TB_SYMBOL_LOCATION_DEPENDENCY;

    switch (tb_symbol_code_locations_address(root, *entry, (TbSymbolAddressSelection_t) {
        .index      = expression.value,
        .byte_order = expression.encoding.byte_order
    }, address)) {
    case TB_SYMBOL_CODE_LOCATIONS_COMPLETE:
        return TB_SYMBOL_LOCATION_COMPLETE;
    case TB_SYMBOL_CODE_LOCATIONS_DEPENDENCY:
        return TB_SYMBOL_LOCATION_DEPENDENCY;
    case TB_SYMBOL_CODE_LOCATIONS_MALFORMED:
        return TB_SYMBOL_LOCATION_MALFORMED;
    case TB_SYMBOL_CODE_LOCATIONS_UNSUPPORTED:
        return TB_SYMBOL_LOCATION_UNSUPPORTED;
    case TB_SYMBOL_CODE_LOCATIONS_INVALID:
        return TB_SYMBOL_LOCATION_INVALID;
    }

    return TB_SYMBOL_LOCATION_INVALID;
}


TbSymbolLocationStatus_e tb_symbol_location_elf(TbSymbolElfLocationRequest_t request,
                                                TbSymbolElfLocation_t       *location)
{
    if (!location || !tb_symbol_record_valid(&request.record) ||
        (request.record.kind != TB_SYMBOL_RECORD_SYMTAB && request.record.kind != TB_SYMBOL_RECORD_DYNSYM) ||
        request.record.section_index != request.table_section ||
        request.entry.section_index != request.storage_section ||
        request.record.record_offset != request.entry.record_offset)
        return TB_SYMBOL_LOCATION_INVALID;
    if (request.object_type != ET_EXEC && request.object_type != ET_DYN)
        return TB_SYMBOL_LOCATION_UNSUPPORTED;
    if (request.address_bytes != 4 && request.address_bytes != 8)
        return TB_SYMBOL_LOCATION_UNSUPPORTED;

    unsigned type = request.entry.raw.info & 0x0fU;
    if (request.entry.reference != TB_SYMBOL_ELF_REF_ORDINARY || (type != STT_OBJECT && type != STT_FUNC) ||
        !(request.section.flags & (uint64_t)SHF_ALLOC) || (request.section.flags & (uint64_t)SHF_TLS) ||
        (request.section.type != SHT_PROGBITS && request.section.type != SHT_NOBITS) ||
        (type == STT_FUNC &&
         (!(request.section.flags & (uint64_t)SHF_EXECINSTR) || request.section.type == SHT_NOBITS)))
        return TB_SYMBOL_LOCATION_UNSUPPORTED;
    if (request.entry.raw.value < request.section.address ||
        !tb_symbol_range(request.entry.raw.value - request.section.address,
                         request.entry.raw.bytes ? request.entry.raw.bytes : 1, request.section.bytes))
        return TB_SYMBOL_LOCATION_MALFORMED;
    if (request.address_bytes == 4 &&
        (request.entry.raw.value > UINT32_MAX ||
         request.entry.raw.bytes > UINT64_C(0x100000000) - request.entry.raw.value))
        return TB_SYMBOL_LOCATION_MALFORMED;

    *location = (TbSymbolElfLocation_t) {
        .record  = request.record,
        .section = request.entry.section_index,
        .address = request.entry.raw.value,
        .bytes   = request.entry.raw.bytes,
        .code    = type == STT_FUNC
    };

    return TB_SYMBOL_LOCATION_COMPLETE;
}
