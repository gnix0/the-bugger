#include "symbol/source_locations_wire.h"
#include "symbol/protocol.h"

#include <string.h>

#define SOURCE_REQUEST_MAGIC UINT64_C(0x5442535100000001)
#define SOURCE_RESULT_MAGIC  UINT64_C(0x5442535200000001)

static bool source_valid(TbSymbolPreparedLocation_t source)
{
    return source.kind == TB_SYMBOL_PREPARE_RECORDED_SOURCE &&
        tb_symbol_record_valid(&source.record) && source.record.kind == TB_SYMBOL_RECORD_DIE &&
        tb_symbol_record_valid(&source.source_record) && source.source_record.kind == TB_SYMBOL_RECORD_DIE &&
        source.record.content_id == source.source_record.content_id && source.source_derivation <= 1 &&
        !source.section && !source.address && !source.bytes && !source.source_row &&
        !source.operation_index &&
        source.line <= INT32_MAX && source.path;
}


static size_t path_bytes(TbSymbolPreparedLocation_t source)
{
    if (!source_valid(source))
        return 0;

    size_t length = strnlen(source.path, 4096);
    return length && length < 4096 ? length + 1 : 0;
}


static void record_put(unsigned char *output, TbSymbolRecordId_t record)
{
    tb_symbol_protocol_put(output, record.content_id, 8);
    tb_symbol_protocol_put(output + 8, (uint64_t)record.kind, 8);
    tb_symbol_protocol_put(output + 16, record.section_index, 8);
    tb_symbol_protocol_put(output + 24, record.unit_offset, 8);
    tb_symbol_protocol_put(output + 32, record.record_offset, 8);
}


static TbSymbolRecordId_t record_get(const unsigned char *input)
{
    uint64_t kind = tb_symbol_protocol_get(input + 8, 8);
    return (TbSymbolRecordId_t) {
        .content_id    = tb_symbol_protocol_get(input, 8),
        .kind          = kind == TB_SYMBOL_RECORD_DIE ? TB_SYMBOL_RECORD_DIE : TB_SYMBOL_RECORD_INVALID,
        .section_index = tb_symbol_protocol_get(input + 16, 8),
        .unit_offset   = tb_symbol_protocol_get(input + 24, 8),
        .record_offset = tb_symbol_protocol_get(input + 32, 8)
    };
}


size_t tb_symbol_source_request_size(TbSymbolSourceLocationsEnvelope_t request)
{
    size_t path = path_bytes(request.source);
    if (!path || !request.line || request.line > INT32_MAX || !request.capacity ||
        request.capacity > TB_SYMBOL_SOURCE_COMPILED_LIMIT || !request.recipe.data ||
        request.recipe.bytes < TB_SYMBOL_DISCOVERY_BUILD_BYTES ||
        request.recipe.bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES -
            TB_SYMBOL_SOURCE_REQUEST_BYTES - path)
        return 0;
    return TB_SYMBOL_SOURCE_REQUEST_BYTES + path + request.recipe.bytes;
}


bool tb_symbol_source_request_encode(TbSymbolSourceLocationsEnvelope_t request, void *output, size_t bytes)
{
    size_t required = tb_symbol_source_request_size(request);
    if (!output || !required || required != bytes)
        return false;

    unsigned char *data = output;
    size_t path = path_bytes(request.source);
    tb_symbol_protocol_put(data, SOURCE_REQUEST_MAGIC, 8);
    record_put(data + 8, request.source.record);
    record_put(data + 48, request.source.source_record);
    tb_symbol_protocol_put(data + 88, request.source.source_derivation, 8);
    tb_symbol_protocol_put(data + 96, request.source.line, 8);
    tb_symbol_protocol_put(data + 104, request.line, 8);
    tb_symbol_protocol_put(data + 112, request.capacity, 8);
    tb_symbol_protocol_put(data + 120, path, 8);
    memcpy(data + TB_SYMBOL_SOURCE_REQUEST_BYTES, request.source.path, path);
    memcpy(data + TB_SYMBOL_SOURCE_REQUEST_BYTES + path, request.recipe.data, request.recipe.bytes);
    return true;
}


bool tb_symbol_source_request_decode(TbSymbolMatchText_t packet, TbSymbolSourceLocationsEnvelope_t *request)
{
    if (!request || !packet.data || packet.bytes < TB_SYMBOL_SOURCE_REQUEST_BYTES ||
        packet.bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES ||
        tb_symbol_protocol_get(packet.data, 8) != SOURCE_REQUEST_MAGIC)
        return false;

    const unsigned char *data = packet.data;
    uint64_t path = tb_symbol_protocol_get(data + 120, 8);
    uint64_t capacity = tb_symbol_protocol_get(data + 112, 8);
    if (path < 2 || path > 4096 || path > packet.bytes - TB_SYMBOL_SOURCE_REQUEST_BYTES ||
        !capacity || capacity > TB_SYMBOL_SOURCE_COMPILED_LIMIT ||
        memchr(data + TB_SYMBOL_SOURCE_REQUEST_BYTES, 0, (size_t)path) !=
            data + TB_SYMBOL_SOURCE_REQUEST_BYTES + path - 1)
        return false;

    TbSymbolSourceLocationsEnvelope_t candidate = {
        .source = {
            .record            = record_get(data + 8),
            .source_record     = record_get(data + 48),
            .kind              = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
            .source_derivation = tb_symbol_protocol_get(data + 88, 8),
            .line              = tb_symbol_protocol_get(data + 96, 8),
            .path              = (const char *)data + TB_SYMBOL_SOURCE_REQUEST_BYTES
        },
        .line     = tb_symbol_protocol_get(data + 104, 8),
        .capacity = (size_t)capacity,
        .recipe = {
            .data  = data + TB_SYMBOL_SOURCE_REQUEST_BYTES + path,
            .bytes = packet.bytes - TB_SYMBOL_SOURCE_REQUEST_BYTES - (size_t)path
        }
    };
    if (tb_symbol_source_request_size(candidate) != packet.bytes)
        return false;
    *request = candidate;
    return true;
}


static void capture_put(unsigned char *output, TbSymbolArtifactCapture_t capture)
{
    tb_symbol_protocol_put(output, capture.context, 8);
    tb_symbol_protocol_put(output + 8, capture.revision, 8);
    tb_symbol_protocol_put(output + 16, capture.content, 8);
    tb_symbol_protocol_put(output + 24, capture.content_revision, 8);
    tb_symbol_protocol_put(output + 32, capture.slot, 8);
    tb_symbol_protocol_put(output + 40, capture.backing.key.device, 8);
    tb_symbol_protocol_put(output + 48, capture.backing.key.inode, 8);
    tb_symbol_protocol_put(output + 56, capture.backing.bytes, 8);
}


static TbSymbolArtifactCapture_t capture_get(const unsigned char *input)
{
    return (TbSymbolArtifactCapture_t) {
        .context          = tb_symbol_protocol_get(input, 8),
        .revision         = tb_symbol_protocol_get(input + 8, 8),
        .content          = tb_symbol_protocol_get(input + 16, 8),
        .content_revision = tb_symbol_protocol_get(input + 24, 8),
        .slot             = tb_symbol_protocol_get(input + 32, 8),
        .backing = {
            .key = {
                .device = tb_symbol_protocol_get(input + 40, 8),
                .inode  = tb_symbol_protocol_get(input + 48, 8)
            },
            .bytes = tb_symbol_protocol_get(input + 56, 8)
        }
    };
}


static bool result_valid(TbSymbolSourceLocationsView_t result)
{
    TbSymbolArtifactCapture_t capture = result.capture;
    return path_bytes(result.source) && capture.context && capture.revision && capture.content &&
        capture.content_revision && capture.slot && capture.backing.bytes &&
        result.source.record.content_id == capture.content &&
        result.record_section_bytes <= capture.backing.bytes &&
        result.source_section_bytes <= capture.backing.bytes &&
        result.source.record.record_offset < result.record_section_bytes &&
        result.source.source_record.record_offset < result.source_section_bytes &&
        result.requested_line && result.requested_line <= result.line && result.line <= INT32_MAX &&
        result.line_section && result.line_bytes && result.line_section_bytes <= capture.backing.bytes &&
        result.line_offset < result.line_section_bytes &&
        result.line_bytes <= result.line_section_bytes - result.line_offset &&
        result.count && result.count <= TB_SYMBOL_SOURCE_COMPILED_LIMIT;
}


static TbSymbolCompiledLocation_t row_get(const unsigned char *input)
{
    return (TbSymbolCompiledLocation_t) {
        .row       = tb_symbol_protocol_get(input, 8),
        .section   = tb_symbol_protocol_get(input + 8, 8),
        .address   = tb_symbol_protocol_get(input + 16, 8),
        .operation = tb_symbol_protocol_get(input + 24, 8)
    };
}


size_t tb_symbol_source_result_size(TbSymbolSourceLocationsView_t result)
{
    if (!result_valid(result) || !result.locations)
        return 0;
    for (size_t i = 0; i < result.count; ++i) {
        TbSymbolCompiledLocation_t row = result.locations[i];
        if (!row.section || row.operation || (i && row.row <= result.locations[i - 1].row))
            return 0;
    }
    return TB_SYMBOL_SOURCE_RESULT_BYTES + path_bytes(result.source) +
        result.count * TB_SYMBOL_SOURCE_ROW_BYTES;
}


bool tb_symbol_source_result_encode(TbSymbolSourceLocationsView_t result, void *output, size_t bytes)
{
    size_t required = tb_symbol_source_result_size(result);
    if (!output || !required || required != bytes)
        return false;

    unsigned char *data = output;
    size_t path = path_bytes(result.source);
    tb_symbol_protocol_put(data, SOURCE_RESULT_MAGIC, 8);
    capture_put(data + 8, result.capture);
    record_put(data + 72, result.source.record);
    record_put(data + 112, result.source.source_record);
    tb_symbol_protocol_put(data + 152, result.source.source_derivation, 8);
    tb_symbol_protocol_put(data + 160, result.source.line, 8);
    tb_symbol_protocol_put(data + 168, result.requested_line, 8);
    tb_symbol_protocol_put(data + 176, result.line, 8);
    tb_symbol_protocol_put(data + 184, result.line_section, 8);
    tb_symbol_protocol_put(data + 192, result.line_offset, 8);
    tb_symbol_protocol_put(data + 200, result.line_bytes, 8);
    tb_symbol_protocol_put(data + 208, result.count, 8);
    tb_symbol_protocol_put(data + 216, path, 8);
    tb_symbol_protocol_put(data + 224, result.record_section_bytes, 8);
    tb_symbol_protocol_put(data + 232, result.source_section_bytes, 8);
    tb_symbol_protocol_put(data + 240, result.line_section_bytes, 8);
    memcpy(data + TB_SYMBOL_SOURCE_RESULT_BYTES, result.source.path, path);
    for (size_t i = 0; i < result.count; ++i) {
        unsigned char *row = data + TB_SYMBOL_SOURCE_RESULT_BYTES + path + i * TB_SYMBOL_SOURCE_ROW_BYTES;
        tb_symbol_protocol_put(row, result.locations[i].row, 8);
        tb_symbol_protocol_put(row + 8, result.locations[i].section, 8);
        tb_symbol_protocol_put(row + 16, result.locations[i].address, 8);
        tb_symbol_protocol_put(row + 24, result.locations[i].operation, 8);
    }
    return true;
}


bool tb_symbol_source_result_decode(TbSymbolMatchText_t packet, TbSymbolCompiledLocation_t *rows,
    size_t capacity, TbSymbolSourceLocationsView_t *result)
{
    if (!rows || !result || !packet.data || packet.bytes < TB_SYMBOL_SOURCE_RESULT_BYTES ||
        tb_symbol_protocol_get(packet.data, 8) != SOURCE_RESULT_MAGIC)
        return false;

    const unsigned char *data = packet.data;
    uint64_t count = tb_symbol_protocol_get(data + 208, 8);
    uint64_t path = tb_symbol_protocol_get(data + 216, 8);
    if (!count || count > TB_SYMBOL_SOURCE_COMPILED_LIMIT || count > capacity || path < 2 || path > 4096 ||
        path > packet.bytes - TB_SYMBOL_SOURCE_RESULT_BYTES ||
        count * TB_SYMBOL_SOURCE_ROW_BYTES != packet.bytes - TB_SYMBOL_SOURCE_RESULT_BYTES - path ||
        memchr(data + TB_SYMBOL_SOURCE_RESULT_BYTES, 0, (size_t)path) !=
            data + TB_SYMBOL_SOURCE_RESULT_BYTES + path - 1)
        return false;

    TbSymbolSourceLocationsView_t candidate = {
        .capture = capture_get(data + 8),
        .source = {
            .record            = record_get(data + 72),
            .source_record     = record_get(data + 112),
            .kind              = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
            .source_derivation = tb_symbol_protocol_get(data + 152, 8),
            .line              = tb_symbol_protocol_get(data + 160, 8),
            .path              = (const char *)data + TB_SYMBOL_SOURCE_RESULT_BYTES
        },
        .locations     = rows,
        .count         = (size_t)count,
        .requested_line = tb_symbol_protocol_get(data + 168, 8),
        .line          = tb_symbol_protocol_get(data + 176, 8),
        .line_section  = tb_symbol_protocol_get(data + 184, 8),
        .line_offset   = tb_symbol_protocol_get(data + 192, 8),
        .line_bytes    = tb_symbol_protocol_get(data + 200, 8),
        .record_section_bytes = tb_symbol_protocol_get(data + 224, 8),
        .source_section_bytes = tb_symbol_protocol_get(data + 232, 8),
        .line_section_bytes   = tb_symbol_protocol_get(data + 240, 8)
    };
    if (!result_valid(candidate))
        return false;

    const unsigned char *encoded = data + TB_SYMBOL_SOURCE_RESULT_BYTES + path;
    uint64_t previous = 0;
    for (size_t i = 0; i < candidate.count; ++i) {
        TbSymbolCompiledLocation_t row = row_get(encoded + i * TB_SYMBOL_SOURCE_ROW_BYTES);
        if (!row.section || row.operation || (i && row.row <= previous))
            return false;
        previous = row.row;
    }
    for (size_t i = 0; i < candidate.count; ++i)
        rows[i] = row_get(encoded + i * TB_SYMBOL_SOURCE_ROW_BYTES);
    *result = candidate;
    return true;
}
