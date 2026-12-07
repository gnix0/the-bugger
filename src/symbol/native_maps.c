#include "symbol/native_maps.h"

#include <elf.h>

typedef struct {
    const unsigned char *data;
    size_t               bytes;
    size_t               cursor;
} MapReader_t;

typedef struct {
    unsigned      radix;
    unsigned char separator;
} NumberFormat_t;

static bool number(MapReader_t *reader, NumberFormat_t format, uint64_t *value)
{
    if (format.radix != 10 && format.radix != 16)
        return false;

    uint64_t candidate = 0;
    size_t   start     = reader->cursor;

    while (reader->cursor < reader->bytes) {
        unsigned char byte = reader->data[reader->cursor];
        if (byte == format.separator)
            break;

        unsigned digit;
        if (byte >= '0' && byte <= '9')
            digit = (unsigned)(byte - '0');
        else if (format.radix == 16 && byte >= 'a' && byte <= 'f')
            digit = (unsigned)(byte - 'a') + 10U;
        else
            return false;

        if (digit >= format.radix || candidate > (UINT64_MAX - digit) / format.radix)
            return false;

        candidate = candidate * format.radix + digit;
        ++reader->cursor;
    }
    if (reader->cursor == start || reader->cursor >= reader->bytes ||
        reader->data[reader->cursor] != format.separator)
        return false;

    ++reader->cursor;
    *value = candidate;
    return true;
}


static void spaces(MapReader_t *reader)
{
    while (reader->cursor < reader->bytes && reader->data[reader->cursor] == ' ')
        ++reader->cursor;
}


static bool permissions(MapReader_t *reader, TbSymbolNativeMap_t *map)
{
    if (reader->cursor > reader->bytes || reader->bytes - reader->cursor < 5)
        return false;

    const unsigned char *value = reader->data + reader->cursor;
    if ((value[0] != 'r' && value[0] != '-') || (value[1] != 'w' && value[1] != '-') ||
        (value[2] != 'x' && value[2] != '-') || (value[3] != 'p' && value[3] != 's') ||
        value[4] != ' ')
        return false;

    map->readable   = value[0] == 'r';
    map->writable   = value[1] == 'w';
    map->executable = value[2] == 'x';
    map->shared     = value[3] == 's';
    reader->cursor += 5;
    return true;
}


bool tb_symbol_native_map_decode(const void *input, size_t bytes, TbSymbolNativeMap_t *map)
{
    if (!input || !map || !bytes || bytes > TB_SYMBOL_NATIVE_MAP_LINE)
        return false;

    const unsigned char *data = input;
    if (data[bytes - 1] != '\n')
        return false;

    MapReader_t reader = {
        .data  = data,
        .bytes = bytes
    };
    TbSymbolNativeMap_t candidate = {0};
    NumberFormat_t hex_dash = {
        .radix     = 16,
        .separator = '-'
    };
    NumberFormat_t hex_space = {
        .radix     = 16,
        .separator = ' '
    };
    NumberFormat_t hex_colon = {
        .radix     = 16,
        .separator = ':'
    };
    if (!number(&reader, hex_dash, &candidate.begin) || !number(&reader, hex_space, &candidate.end) ||
        candidate.begin >= candidate.end)
        return false;

    spaces(&reader);
    if (!permissions(&reader, &candidate))
        return false;
    spaces(&reader);
    if (!number(&reader, hex_space, &candidate.offset))
        return false;
    spaces(&reader);
    if (!number(&reader, hex_colon, &candidate.device_major) ||
        !number(&reader, hex_space, &candidate.device_minor))
        return false;

    spaces(&reader);
    size_t inode_end = reader.cursor;
    while (inode_end < bytes && data[inode_end] >= '0' && data[inode_end] <= '9')
        ++inode_end;
    if (inode_end >= bytes || (data[inode_end] != ' ' && data[inode_end] != '\n') ||
        (data[inode_end] == '\n' && inode_end != bytes - 1))
        return false;
    NumberFormat_t decimal = {
        .radix     = 10,
        .separator = data[inode_end]
    };
    if (!number(&reader, decimal, &candidate.inode))
        return false;

    /* Pathname bytes are deliberately not interpreted. procfs does not provide
     * an unambiguous reversible encoding for every possible filesystem name. */
    while (reader.cursor < bytes) {
        unsigned char byte = data[reader.cursor++];
        if (!byte || (byte == '\n' && reader.cursor != bytes))
            return false;
    }

    *map = candidate;
    return true;
}


bool tb_symbol_native_maps_valid(TbSymbolNativeMaps_t maps)
{
    if (!maps.entries || !maps.count || maps.count > TB_SYMBOL_NATIVE_MAPS)
        return false;

    for (size_t i = 0; i < maps.count; ++i) {
        const TbSymbolNativeMap_t *entry = &maps.entries[i];
        if (entry->begin >= entry->end || (i && maps.entries[i - 1].end > entry->begin))
            return false;
    }
    return true;
}


TbSymbolNativeLoadStatus_e tb_symbol_native_load_init(TbSymbolNativeLoad_t *load,
    TbSymbolNativeLoadRequest_t request)
{
    if (!load || !request.maps.entries || !request.maps.count ||
        request.maps.count > TB_SYMBOL_NATIVE_MAPS || !request.file.inode ||
        !request.page_bytes || (request.page_bytes & (request.page_bytes - 1)) ||
        request.program.type != PT_LOAD || !request.program.memory_bytes ||
        request.program.file_bytes > request.program.memory_bytes ||
        request.program.offset % request.page_bytes != request.program.virtual_address % request.page_bytes ||
        request.runtime_begin % request.page_bytes != request.program.virtual_address % request.page_bytes)
        return TB_SYMBOL_NATIVE_LOAD_INVALID;

    uint64_t end;
    uint64_t file_end;
    if (!tb_symbol_add(request.runtime_begin, request.program.memory_bytes, &end) ||
        !tb_symbol_add(request.runtime_begin, request.program.file_bytes, &file_end) ||
        request.program.file_bytes > UINT64_MAX - request.program.offset)
        return TB_SYMBOL_NATIVE_LOAD_INVALID;

    uint64_t padding = file_end % request.page_bytes;
    if (padding)
        padding = request.page_bytes - padding;
    uint64_t page_end;
    if (!tb_symbol_add(file_end, padding, &page_end))
        return TB_SYMBOL_NATIVE_LOAD_INVALID;

    *load = (TbSymbolNativeLoad_t) {
        .request       = request,
        .cursor        = request.runtime_begin,
        .end           = end,
        .file_end      = file_end,
        .file_page_end = request.program.file_bytes ? page_end : request.runtime_begin,
        .status        = TB_SYMBOL_NATIVE_LOAD_PENDING,
        .initialized   = true
    };
    return load->status;
}


static bool file_mapping(const TbSymbolNativeLoad_t *load, const TbSymbolNativeMap_t *map)
{
    const TbSymbolNativeLoadRequest_t *request = &load->request;
    if (map->device_major != request->file.device_major || map->device_minor != request->file.device_minor ||
        map->inode != request->file.inode || load->cursor >= load->file_page_end)
        return false;

    uint64_t expected;
    uint64_t actual;
    return tb_symbol_add(request->program.offset, load->cursor - request->runtime_begin, &expected) &&
           tb_symbol_add(map->offset, load->cursor - map->begin, &actual) && actual == expected;
}


TbSymbolNativeLoadStatus_e tb_symbol_native_load_step(TbSymbolNativeLoad_t *load, size_t max_steps)
{
    if (!load || !load->initialized || !max_steps || max_steps > 256)
        return TB_SYMBOL_NATIVE_LOAD_INVALID;
    if (load->status != TB_SYMBOL_NATIVE_LOAD_PENDING)
        return load->status;

    for (size_t step = 0; step < max_steps; ++step) {
        if (load->cursor == load->end) {
            load->status = TB_SYMBOL_NATIVE_LOAD_COMPLETE;
            break;
        }
        if (load->mapping >= load->request.maps.count) {
            load->status = TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED;
            break;
        }
        const TbSymbolNativeMap_t *map = &load->request.maps.entries[load->mapping];
        if (map->begin >= map->end || (load->mapping &&
            load->request.maps.entries[load->mapping - 1].end > map->begin)) {
            load->status = TB_SYMBOL_NATIVE_LOAD_INVALID;
            break;
        }
        if (map->end <= load->cursor) {
            ++load->mapping;
            ++load->progress;
            continue;
        }
        if (map->begin > load->cursor || map->shared) {
            load->status = TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED;
            break;
        }

        uint64_t end = map->end < load->end ? map->end : load->end;
        if (map->inode) {
            if (!file_mapping(load, map) || end > load->file_page_end) {
                load->status = TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED;
                break;
            }
        } else if (load->cursor < load->file_end || map->device_major || map->device_minor || map->offset) {
            load->status = TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED;
            break;
        }

        load->cursor = end;
        ++load->mapping;
        ++load->progress;
    }
    return load->status;
}
