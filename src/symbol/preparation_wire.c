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
