#include "symbol/record_prepare.h"
#include "symbol/protocol.h"

#include <string.h>

bool tb_symbol_record_preparation_decode(TbSymbolMatchText_t payload, TbSymbolRecordPreparation_t *view)
{
    if (!view || !payload.data || payload.bytes != TB_SYMBOL_PREPARATION_BYTES)
        return false;

    uint64_t fields[24];
    for (size_t i = 0; i < 24; ++i)
        fields[i] = tb_symbol_protocol_get(payload.data + i * 8, 8);
    if (fields[0] != UINT64_C(0x5442505200000001) || fields[23] > 8 ||
        fields[10] > TB_SYMBOL_RECORD_DYNSYM || fields[14] < TB_SYMBOL_PREPARE_CODE ||
        fields[14] > TB_SYMBOL_PREPARE_DATA || fields[21] > 1 || !fields[18])
        return false;

    TbSymbolRecordPreparation_t candidate = {
        .capture               = {
            .context          = fields[1],
            .revision         = fields[2],
            .content          = fields[3],
            .content_revision = fields[4],
            .slot             = fields[5],
            .backing          = {
                .key   = {
                    .device = fields[6],
                    .inode  = fields[7]
                },
                .bytes = fields[8]
            }
        },
        .location              = {
            .record  = {
                .content_id    = fields[9],
                .kind          = (TbSymbolRecordKind_e)fields[10],
                .section_index = fields[11],
                .unit_offset   = fields[12],
                .record_offset = fields[13]
            },
            .kind    = (TbSymbolPrepareKind_e)fields[14],
            .section = fields[15],
            .address = fields[16],
            .bytes   = fields[17]
        },
        .metadata_bytes        = fields[18],
        .address_section       = fields[19],
        .address_offset        = fields[20],
        .indexed               = fields[21] != 0,
        .address_section_bytes = fields[22],
        .address_bytes         = (unsigned)fields[23]
    };
    if (!tb_symbol_record_valid(&candidate.location.record) ||
        candidate.location.record.content_id != candidate.capture.content || !candidate.capture.context ||
        !candidate.capture.revision || !candidate.capture.content_revision || !candidate.capture.slot ||
        !candidate.capture.backing.bytes ||
        candidate.location.record.record_offset >= candidate.metadata_bytes ||
        (candidate.indexed != (candidate.address_section != UINT64_MAX)) ||
        candidate.metadata_bytes > candidate.capture.backing.bytes ||
        (candidate.indexed && candidate.location.record.kind != TB_SYMBOL_RECORD_DIE) ||
        (!candidate.indexed && (candidate.address_offset || candidate.address_bytes ||
                               candidate.address_section_bytes)) ||
        (candidate.indexed && ((candidate.address_bytes != 1 && candidate.address_bytes != 2 &&
                               candidate.address_bytes != 4 && candidate.address_bytes != 8) ||
                              !tb_symbol_range(candidate.address_offset, candidate.address_bytes,
                                               candidate.address_section_bytes))))
        return false;

    *view = candidate;
    return true;
}


bool tb_symbol_record_preparation_encode(TbSymbolRecordPreparation_t view, void *output, size_t bytes)
{
    TbSymbolRecordId_t source = view.location.source_record;
    if (!output || bytes != TB_SYMBOL_PREPARATION_BYTES || view.location.path || view.location.line ||
        view.location.source_derivation || source.kind != TB_SYMBOL_RECORD_INVALID || source.content_id ||
        source.section_index || source.unit_offset || source.record_offset)
        return false;

    TbSymbolArtifactCapture_t capture = view.capture;
    TbSymbolRecordId_t record = view.location.record;
    uint64_t fields[] = {
        UINT64_C(0x5442505200000001), capture.context, capture.revision, capture.content,
        capture.content_revision, capture.slot, capture.backing.key.device, capture.backing.key.inode,
        capture.backing.bytes, record.content_id, record.kind, record.section_index, record.unit_offset,
        record.record_offset, view.location.kind, view.location.section, view.location.address,
        view.location.bytes, view.metadata_bytes, view.address_section, view.address_offset, view.indexed,
        view.address_section_bytes, view.address_bytes
    };
    unsigned char encoded[TB_SYMBOL_PREPARATION_BYTES];
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
        tb_symbol_protocol_put(encoded + i * 8, fields[i], 8);

    TbSymbolRecordPreparation_t checked;
    if (!tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
        .data  = encoded,
        .bytes = sizeof(encoded)
    }, &checked))
        return false;

    memcpy(output, encoded, sizeof(encoded));
    return true;
}


bool tb_symbol_scalar_preparation_encode(TbSymbolRecordPreparation_t location,
    const TbSymbolScalarDescription_t *scalar, void *output, size_t bytes)
{
    if (!scalar || !output || bytes != TB_SYMBOL_SCALAR_PREPARATION_BYTES ||
        !tb_symbol_scalar_schema(&scalar->schema) || !scalar->count ||
        scalar->count > TB_SYMBOL_SCALAR_TYPES)
        return false;

    unsigned char *encoded = output;
    memset(encoded, 0, bytes);
    if (!tb_symbol_record_preparation_encode(location, encoded, TB_SYMBOL_PREPARATION_BYTES))
        return false;
    uint64_t header[] = {
        UINT64_C(0x5442534300000001), scalar->schema.kind, scalar->schema.byte_order,
        scalar->schema.bytes, (scalar->schema.enum_signed ? UINT64_C(1) : 0) |
            (scalar->schema.read_only ? UINT64_C(2) : 0), scalar->schema.enumerators, scalar->count
    };
    size_t at = TB_SYMBOL_PREPARATION_BYTES;
    for (size_t i = 0; i < sizeof(header) / sizeof(header[0]); ++i, at += 8)
        tb_symbol_protocol_put(encoded + at, header[i], 8);
    for (size_t i = 0; i < TB_SYMBOL_SCALAR_TYPES; ++i) {
        if (i >= scalar->count) {
            at += 48;
            continue;
        }
        TbSymbolRecordId_t record = scalar->records[i];
        uint64_t values[] = {record.content_id, record.kind, record.section_index, record.unit_offset,
                             record.record_offset, scalar->section_bytes[i]};
        for (size_t j = 0; j < 6; ++j, at += 8)
            tb_symbol_protocol_put(encoded + at, i < scalar->count ? values[j] : 0, 8);
    }
    for (size_t i = 0; i < TB_SYMBOL_SCALAR_ENUMS; ++i) {
        if (i < scalar->schema.enumerators) {
            tb_symbol_protocol_put(encoded + at, scalar->schema.values[i].bits, 8);
            memcpy(encoded + at + 8, scalar->schema.values[i].name,
                   strlen(scalar->schema.values[i].name) + 1);
        }
        at += 8 + TB_SYMBOL_SCALAR_NAME;
    }

    return at == bytes;
}


bool tb_symbol_scalar_preparation_decode(TbSymbolMatchText_t payload,
    TbSymbolRecordPreparation_t *location, TbSymbolScalarDescription_t *scalar)
{
    if (!location || !scalar || payload.bytes != TB_SYMBOL_SCALAR_PREPARATION_BYTES || !payload.data)
        return false;

    TbSymbolRecordPreparation_t selected;
    if (!tb_symbol_record_preparation_decode((TbSymbolMatchText_t) {
        .data  = payload.data,
        .bytes = TB_SYMBOL_PREPARATION_BYTES
    }, &selected) || selected.location.kind != TB_SYMBOL_PREPARE_DATA ||
        selected.location.record.kind != TB_SYMBOL_RECORD_DIE)
        return false;
    size_t at = TB_SYMBOL_PREPARATION_BYTES;
    uint64_t header[7];
    for (size_t i = 0; i < 7; ++i, at += 8)
        header[i] = tb_symbol_protocol_get(payload.data + at, 8);
    if (header[0] != UINT64_C(0x5442534300000001) || header[1] > TB_SYMBOL_SCALAR_BINARY64 ||
        header[2] > TB_SYMBOL_BIG_ENDIAN || header[3] > 8 || header[4] > 3 ||
        header[5] > TB_SYMBOL_SCALAR_ENUMS || !header[6] || header[6] > TB_SYMBOL_SCALAR_TYPES)
        return false;
    TbSymbolScalarDescription_t candidate = {0};
    candidate.schema.kind = (TbSymbolScalarKind_e)header[1];
    candidate.schema.byte_order = (TbSymbolByteOrder_e)header[2];
    candidate.schema.bytes = (unsigned)header[3];
    candidate.schema.enum_signed = (header[4] & 1U) != 0;
    candidate.schema.read_only = (header[4] & 2U) != 0;
    candidate.schema.enumerators = (size_t)header[5];
    candidate.count = (size_t)header[6];
    for (size_t i = 0; i < TB_SYMBOL_SCALAR_TYPES; ++i) {
        uint64_t values[6];
        for (size_t j = 0; j < 6; ++j, at += 8)
            values[j] = tb_symbol_protocol_get(payload.data + at, 8);
        if (i >= candidate.count) {
            for (size_t j = 0; j < 6; ++j) {
                if (values[j])
                    return false;
            }
            continue;
        }
        if (values[1] != TB_SYMBOL_RECORD_DIE || values[0] != selected.capture.content ||
            !values[5] || values[5] > selected.capture.backing.bytes || values[4] >= values[5])
            return false;
        candidate.records[i] = (TbSymbolRecordId_t) {
            .content_id    = values[0],
            .kind          = TB_SYMBOL_RECORD_DIE,
            .section_index = values[2],
            .unit_offset   = values[3],
            .record_offset = values[4]
        };
        candidate.section_bytes[i] = values[5];
        if (!tb_symbol_record_valid(&candidate.records[i]))
            return false;
        for (size_t j = 0; j < i; ++j) {
            if (tb_symbol_record_equal(&candidate.records[i], &candidate.records[j]))
                return false;
        }
    }
    for (size_t i = 0; i < TB_SYMBOL_SCALAR_ENUMS; ++i) {
        if (i < candidate.schema.enumerators) {
            candidate.schema.values[i].bits = tb_symbol_protocol_get(payload.data + at, 8);
            memcpy(candidate.schema.values[i].name, payload.data + at + 8, TB_SYMBOL_SCALAR_NAME);
            size_t length = strnlen(candidate.schema.values[i].name, TB_SYMBOL_SCALAR_NAME);
            if (!length || length == TB_SYMBOL_SCALAR_NAME)
                return false;
            for (size_t j = length + 1; j < TB_SYMBOL_SCALAR_NAME; ++j) {
                if (candidate.schema.values[i].name[j])
                    return false;
            }
        } else {
            for (size_t j = 0; j < 8 + TB_SYMBOL_SCALAR_NAME; ++j) {
                if (payload.data[at + j])
                    return false;
            }
        }
        at += 8 + TB_SYMBOL_SCALAR_NAME;
    }
    if (!tb_symbol_record_equal(&candidate.records[0], &selected.location.record) ||
        !tb_symbol_scalar_schema(&candidate.schema) || selected.location.bytes != candidate.schema.bytes)
        return false;

    *location = selected;
    *scalar   = candidate;
    return true;
}
