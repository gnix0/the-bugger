#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Bounded protected-root spelling. */
#include "discovery_internal.h"

#include <string.h>

static const unsigned char build_magic[] = {0x54, 0x42, 0x44, 0x42, 0, 0, 0, 1};
static const unsigned char window_magic[] = {0x54, 0x42, 0x44, 0x57, 0, 0, 0, 1};
static const unsigned char receipt_magic[] = {0x54, 0x42, 0x44, 0x52, 0, 0, 0, 1};

static bool profile(unsigned provenance)
{
    return provenance == TB_SYMBOL_SEARCH_DWARF ||
           (provenance && !(provenance &
              ~((unsigned)TB_SYMBOL_SEARCH_SYMTAB | (unsigned)TB_SYMBOL_SEARCH_DYNSYM)));
}


static bool capture_valid(TbSymbolArtifactCapture_t capture)
{
    return capture.context && capture.revision && capture.content && capture.content_revision &&
           capture.slot && capture.backing.bytes && capture.backing.bytes <= INT64_MAX;
}


static bool recipe(TbSymbolDiscoveryBuild_t request)
{
    if (!request.handle || !capture_valid(request.capture) || !profile(request.provenance) ||
        (request.origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY &&
         request.origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION) ||
        !request.entry_limit || !request.index_bytes || !request.temporary_bytes) {
        return false;
    }
    if (request.provenance != TB_SYMBOL_SEARCH_DWARF)
        return !request.selection_count && !request.association_count;

    return request.sources.scopes && request.sources.units && request.sources.abbreviations &&
           request.sources.dies && request.sources.attributes && request.semantics.scope_nodes &&
           request.semantics.scope_edges && request.semantics.relationship_nodes &&
           request.semantics.inline_facts && request.text_bytes && request.line_entries &&
           request.line_fields && request.line_rows && request.line_files && request.path_bytes &&
           request.selection_count <= request.sources.scopes;
}


static void capture_put(unsigned char *output, TbSymbolArtifactCapture_t capture)
{
    uint64_t fields[] = {capture.context, capture.revision, capture.content, capture.content_revision,
                         capture.slot, capture.backing.bytes, capture.backing.key.device,
                         capture.backing.key.inode};
    for (size_t i = 0; i < 8; ++i)
        tb_symbol_protocol_put(output + i * 8U, fields[i], 8);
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
            .bytes = tb_symbol_protocol_get(input + 40, 8),
            .key = {
                .device = tb_symbol_protocol_get(input + 48, 8),
                .inode  = tb_symbol_protocol_get(input + 56, 8)
            }
        }
    };
}


size_t tb_symbol_discovery_build_size(TbSymbolDiscoveryBuild_t request)
{
    if (!recipe(request) || !request.root ||
        (request.origin_path.bytes && !request.origin_path.data) ||
        (request.image_directory.bytes && !request.image_directory.data) ||
        (request.selection_count && !request.selections) ||
        (request.association_count && !request.associations)) {
        return 0;
    }

    size_t root = strnlen(request.root, TB_SYMBOL_WIRE_MAX_PAYLOAD);
    if (!root || root == TB_SYMBOL_WIRE_MAX_PAYLOAD)
        return 0;

    size_t remaining = TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES -
                       TB_SYMBOL_DISCOVERY_BUILD_BYTES;
    if (request.selection_count > remaining / 24)
        return 0;
    remaining -= request.selection_count * 24;
    if (request.association_count > remaining / 16)
        return 0;
    remaining -= request.association_count * 16;
    if (root + 1 > remaining)
        return 0;
    remaining -= root + 1;
    if (request.origin_path.bytes > remaining)
        return 0;
    remaining -= request.origin_path.bytes;
    if (request.image_directory.bytes > remaining)
        return 0;
    remaining -= request.image_directory.bytes;

    return TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES - remaining;
}


bool tb_symbol_discovery_build_encode(TbSymbolDiscoveryBuild_t request, void *output, size_t bytes)
{
    size_t expected = tb_symbol_discovery_build_size(request);
    if (!output || !expected || bytes != expected)
        return false;

    unsigned char *data = output;
    memcpy(data, build_magic, sizeof(build_magic));
    tb_symbol_protocol_put(data + 8, request.handle, 8);
    capture_put(data + 16, request.capture);
    uint64_t fields[] = {
        request.root_key.device, request.root_key.inode,
        request.entry_limit, request.index_bytes, request.temporary_bytes,
        request.sources.scopes, request.sources.units, request.sources.abbreviations,
        request.sources.dies, request.sources.attributes, request.semantics.scope_nodes,
        request.semantics.scope_edges, request.semantics.relationship_nodes, request.semantics.inline_facts,
        request.text_bytes, request.line_entries, request.line_fields, request.line_rows,
        request.line_files, request.path_bytes, request.string_section, request.line_string_section,
        request.offset_section, request.line_section
    };
    for (size_t i = 0; i < 24; ++i)
        tb_symbol_protocol_put(data + 80 + i * 8U, fields[i], 8);

    size_t root = strlen(request.root) + 1;
    uint32_t counts[] = {request.provenance, (uint32_t)request.origin, (uint32_t)request.selection_count,
                        (uint32_t)request.association_count, (uint32_t)root,
                        (uint32_t)request.origin_path.bytes, (uint32_t)request.image_directory.bytes, 0};
    for (size_t i = 0; i < 8; ++i)
        tb_symbol_protocol_put(data + 272 + i * 4U, counts[i], 4);

    size_t at = TB_SYMBOL_DISCOVERY_BUILD_BYTES;
    for (size_t i = 0; i < request.selection_count; ++i) {
        TbSymbolDwarfSourceSelection_t selected = request.selections[i];
        tb_symbol_protocol_put(data + at, selected.section_index, 8);
        tb_symbol_protocol_put(data + at + 8, selected.abbrev_section, 8);
        tb_symbol_protocol_put(data + at + 16, (uint64_t)selected.kind, 8);
        at += 24;
    }
    for (size_t i = 0; i < request.association_count; ++i) {
        tb_symbol_protocol_put(data + at, request.associations[i].source_scope, 8);
        tb_symbol_protocol_put(data + at + 8, request.associations[i].info_scope, 8);
        at += 16;
    }

    memcpy(data + at, request.root, root);
    at += root;
    if (request.origin_path.bytes)
        memcpy(data + at, request.origin_path.data, request.origin_path.bytes);
    at += request.origin_path.bytes;
    if (request.image_directory.bytes)
        memcpy(data + at, request.image_directory.data, request.image_directory.bytes);

    return true;
}


TbSymbolOutcome_e tb_symbol_discovery_build_header(const unsigned char *input, size_t bytes,
    TbSymbolDiscoveryBuild_t *request)
{
    if (!input || !request || bytes < TB_SYMBOL_DISCOVERY_BUILD_BYTES ||
        bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES || memcmp(input, "TBDB", 4) != 0) {
        return TB_SYMBOL_MALFORMED;
    }
    if (tb_symbol_protocol_get(input + 4, 4) != 1)
        return TB_SYMBOL_UNSUPPORTED;
    if (tb_symbol_protocol_get(input + 300, 4))
        return TB_SYMBOL_MALFORMED;

    uint64_t words[24];
    for (size_t i = 0; i < 24; ++i) {
        words[i] = tb_symbol_protocol_get(input + 80 + i * 8U, 8);
        if (i >= 2 && i < 20 && words[i] > SIZE_MAX)
            return TB_SYMBOL_RESOURCE_FAILURE;
    }

    TbSymbolDiscoveryBuild_t value = {
        .handle      = tb_symbol_protocol_get(input + 8, 8),
        .capture     = capture_get(input + 16),
        .root_key = {
            .device = words[0],
            .inode  = words[1]
        },
        .entry_limit     = (size_t)words[2],
        .index_bytes     = (size_t)words[3],
        .temporary_bytes = (size_t)words[4],
        .sources = {
            .scopes        = (size_t)words[5],
            .units         = (size_t)words[6],
            .abbreviations = (size_t)words[7],
            .dies          = (size_t)words[8],
            .attributes    = (size_t)words[9]
        },
        .semantics = {
            .scope_nodes        = (size_t)words[10],
            .scope_edges        = (size_t)words[11],
            .relationship_nodes = (size_t)words[12],
            .inline_facts       = (size_t)words[13]
        },
        .text_bytes          = (size_t)words[14],
        .line_entries        = (size_t)words[15],
        .line_fields         = (size_t)words[16],
        .line_rows           = (size_t)words[17],
        .line_files          = (size_t)words[18],
        .path_bytes          = (size_t)words[19],
        .string_section      = words[20],
        .line_string_section = words[21],
        .offset_section      = words[22],
        .line_section        = words[23],
        .provenance          = (unsigned)tb_symbol_protocol_get(input + 272, 4),
        .origin              = (TbSymbolCompanionOrigin_e)tb_symbol_protocol_get(input + 276, 4),
        .selection_count     = (size_t)tb_symbol_protocol_get(input + 280, 4),
        .association_count   = (size_t)tb_symbol_protocol_get(input + 284, 4)
    };
    size_t remaining = bytes - TB_SYMBOL_DISCOVERY_BUILD_BYTES;
    if (!recipe(value) || value.selection_count > remaining / 24)
        return TB_SYMBOL_MALFORMED;
    remaining -= value.selection_count * 24;
    if (value.association_count > remaining / 16)
        return TB_SYMBOL_MALFORMED;
    remaining -= value.association_count * 16;

    size_t root = (size_t)tb_symbol_protocol_get(input + 288, 4);
    size_t origin = (size_t)tb_symbol_protocol_get(input + 292, 4);
    size_t image = (size_t)tb_symbol_protocol_get(input + 296, 4);
    if (root < 2 || root > remaining || origin > remaining - root || image != remaining - root - origin)
        return TB_SYMBOL_MALFORMED;

    size_t at = bytes - remaining;
    value.root = (const char *)input + at;
    value.origin_path = (TbSymbolMatchText_t) {
        .data  = input + at + root,
        .bytes = origin
    };
    value.image_directory = (TbSymbolMatchText_t) {
        .data  = image ? input + at + root + origin : NULL,
        .bytes = image
    };
    *request = value;

    return TB_SYMBOL_SUCCESS;
}


size_t tb_symbol_discovery_window_size(TbSymbolDiscoveryWindow_t request)
{
    if ((request.kinds & ~3U) || (request.roles & ~3U) ||
        (request.provenance & ~7U) || (request.origins & ~3U) ||
        !request.handle || !request.process_generation || !request.query.request || !request.query.consumer ||
        !request.query.revision || !request.query.generation ||
        request.name.mode > TB_SYMBOL_MATCH_SUBSTRING ||
        request.name.mode < TB_SYMBOL_MATCH_EXACT || request.path.mode > TB_SYMBOL_MATCH_SUBSTRING ||
        request.path.mode < TB_SYMBOL_MATCH_EXACT ||
        (request.name.text.bytes && !request.name.text.data) ||
        (request.path.text.bytes && !request.path.text.data) ||
        (!request.filter_path && request.path.text.bytes)) {
        return 0;
    }

    size_t remaining = TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES -
                       TB_SYMBOL_DISCOVERY_WINDOW_BYTES;
    if (request.name.text.bytes > remaining || request.path.text.bytes > remaining - request.name.text.bytes)
        return 0;

    return TB_SYMBOL_DISCOVERY_WINDOW_BYTES + request.name.text.bytes + request.path.text.bytes;
}


bool tb_symbol_discovery_window_encode(TbSymbolDiscoveryWindow_t request, void *output, size_t bytes)
{
    if (!output || !bytes || bytes != tb_symbol_discovery_window_size(request))
        return false;

    unsigned char *data = output;
    memcpy(data, window_magic, sizeof(window_magic));
    uint64_t words[] = {request.handle, request.process_generation,
                        request.query.request, request.query.consumer,
                        request.query.revision, request.query.generation, request.begin};
    for (size_t i = 0; i < 7; ++i)
        tb_symbol_protocol_put(data + 8 + i * 8U, words[i], 8);

    unsigned flags = (request.name.ascii_insensitive ? 1U : 0U) |
                     (request.path.ascii_insensitive ? 2U : 0U) | (request.filter_path ? 4U : 0U);
    uint32_t fields[] = {request.kinds, request.roles, request.provenance, request.origins,
                        (uint32_t)request.name.mode, (uint32_t)request.path.mode, flags,
                        (uint32_t)request.name.text.bytes, (uint32_t)request.path.text.bytes, 0, 0, 0};
    for (size_t i = 0; i < 12; ++i)
        tb_symbol_protocol_put(data + 64 + i * 4U, fields[i], 4);
    if (request.name.text.bytes)
        memcpy(data + TB_SYMBOL_DISCOVERY_WINDOW_BYTES, request.name.text.data, request.name.text.bytes);
    if (request.path.text.bytes)
        memcpy(data + TB_SYMBOL_DISCOVERY_WINDOW_BYTES + request.name.text.bytes,
               request.path.text.data, request.path.text.bytes);

    return true;
}


TbSymbolOutcome_e tb_symbol_discovery_window_decode(const unsigned char *input, size_t bytes,
    TbSymbolDiscoveryWindow_t *request)
{
    if (!input || !request || bytes < TB_SYMBOL_DISCOVERY_WINDOW_BYTES ||
        bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES || memcmp(input, "TBDW", 4) != 0) {
        return TB_SYMBOL_MALFORMED;
    }
    if (tb_symbol_protocol_get(input + 4, 4) != 1)
        return TB_SYMBOL_UNSUPPORTED;

    uint64_t fields[12];
    for (size_t i = 0; i < 12; ++i)
        fields[i] = tb_symbol_protocol_get(input + 64 + i * 4U, 4);
    size_t available = bytes - TB_SYMBOL_DISCOVERY_WINDOW_BYTES;
    if (fields[6] > 7 || fields[7] > available || fields[8] != available - fields[7] ||
        fields[9] || fields[10] || fields[11] || fields[4] > TB_SYMBOL_MATCH_SUBSTRING ||
        fields[5] > TB_SYMBOL_MATCH_SUBSTRING) {
        return TB_SYMBOL_MALFORMED;
    }

    TbSymbolDiscoveryWindow_t value = {
        .handle             = tb_symbol_protocol_get(input + 8, 8),
        .process_generation = tb_symbol_protocol_get(input + 16, 8),
        .query = {
            .request    = tb_symbol_protocol_get(input + 24, 8),
            .consumer   = tb_symbol_protocol_get(input + 32, 8),
            .revision   = tb_symbol_protocol_get(input + 40, 8),
            .generation = tb_symbol_protocol_get(input + 48, 8)
        },
        .begin      = tb_symbol_protocol_get(input + 56, 8),
        .kinds      = (unsigned)fields[0],
        .roles      = (unsigned)fields[1],
        .provenance = (unsigned)fields[2],
        .origins    = (unsigned)fields[3],
        .name = {
            .text = {
                .data  = input + TB_SYMBOL_DISCOVERY_WINDOW_BYTES,
                .bytes = (size_t)fields[7]
            },
            .mode              = (TbSymbolMatchMode_e)fields[4],
            .ascii_insensitive = (fields[6] & 1U) != 0
        },
        .path = {
            .text = {
                .data  = input + TB_SYMBOL_DISCOVERY_WINDOW_BYTES + (size_t)fields[7],
                .bytes = (size_t)fields[8]
            },
            .mode              = (TbSymbolMatchMode_e)fields[5],
            .ascii_insensitive = (fields[6] & 2U) != 0
        },
        .filter_path = (fields[6] & 4U) != 0
    };
    if (tb_symbol_discovery_window_size(value) != bytes)
        return TB_SYMBOL_MALFORMED;

    *request = value;

    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_discovery_receipt_encode(const TbSymbolDiscoveryReceipt_t *receipt, unsigned char *output)
{
    if (!receipt || !output)
        return false;

    memset(output, 0, TB_SYMBOL_DISCOVERY_RECEIPT_BYTES);
    memcpy(output, receipt_magic, sizeof(receipt_magic));
    tb_symbol_protocol_put(output + 8, receipt->handle, 8);
    capture_put(output + 16, receipt->capture);
    tb_symbol_protocol_put(output + 80, (uint64_t)receipt->origin, 4);
    tb_symbol_protocol_put(output + 84, receipt->provenance, 4);
    tb_symbol_protocol_put(output + 88, receipt->records, 8);
    tb_symbol_protocol_put(output + 344, receipt->process_generation, 8);
    uint64_t counts[] = {
        receipt->elf.selected_tables,
        receipt->elf.validated_tables,
        receipt->elf.unsupported_tables,
        receipt->elf.raw_entries,
        receipt->elf.definitions,
        receipt->elf.tls_definitions,
        receipt->elf.undefined_entries,
        receipt->elf.special_entries,
        receipt->elf.untyped_entries,
        receipt->elf.other_entries,
        receipt->elf.unsupported_entries,
        receipt->dwarf.candidates,
        receipt->dwarf.definitions,
        receipt->dwarf.declarations,
        receipt->dwarf.functions,
        receipt->dwarf.nonlocal_data,
        receipt->dwarf.local_data,
        receipt->dwarf.inline_instances,
        receipt->dwarf.unsupported_records,
        receipt->dwarf.partial_names,
        receipt->dwarf.partial_sources,
        receipt->dwarf.source_derivations,
        receipt->dwarf.sources.scopes,
        receipt->dwarf.sources.unsupported_scopes,
        receipt->dwarf.sources.units,
        receipt->dwarf.sources.available_units,
        receipt->dwarf.sources.unsupported_units,
        receipt->dwarf.sources.dependent_units,
        receipt->dwarf.sources.abbreviations,
        receipt->dwarf.sources.dies,
        receipt->dwarf.sources.attributes
    };
    for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); ++i)
        tb_symbol_protocol_put(output + 96 + i * 8U, counts[i], 8);

    return true;
}


static bool partition(uint64_t total, const uint64_t *parts, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        if (parts[i] > total)
            return false;
        total -= parts[i];
    }

    return total == 0;
}


bool tb_symbol_discovery_receipt_decode(const void *input, size_t bytes, TbSymbolDiscoveryReceipt_t *receipt)
{
    if (!input || !receipt || bytes != TB_SYMBOL_DISCOVERY_RECEIPT_BYTES)
        return false;

    const unsigned char *data = input;
    if (memcmp(data, receipt_magic, sizeof(receipt_magic)) != 0)
        return false;
    for (size_t i = 352; i < bytes; ++i) {
        if (data[i])
            return false;
    }

    TbSymbolDiscoveryReceipt_t value = {
        .handle             = tb_symbol_protocol_get(data + 8, 8),
        .process_generation = tb_symbol_protocol_get(data + 344, 8),
        .capture            = capture_get(data + 16),
        .origin             = (TbSymbolCompanionOrigin_e)tb_symbol_protocol_get(data + 80, 4),
        .provenance         = (unsigned)tb_symbol_protocol_get(data + 84, 4),
        .records            = tb_symbol_protocol_get(data + 88, 8)
    };
    value.elf.selected_tables     = tb_symbol_protocol_get(data + 96, 8);
    value.elf.validated_tables    = tb_symbol_protocol_get(data + 104, 8);
    value.elf.unsupported_tables  = tb_symbol_protocol_get(data + 112, 8);
    value.elf.raw_entries         = tb_symbol_protocol_get(data + 120, 8);
    value.elf.definitions         = tb_symbol_protocol_get(data + 128, 8);
    value.elf.tls_definitions     = tb_symbol_protocol_get(data + 136, 8);
    value.elf.undefined_entries   = tb_symbol_protocol_get(data + 144, 8);
    value.elf.special_entries     = tb_symbol_protocol_get(data + 152, 8);
    value.elf.untyped_entries     = tb_symbol_protocol_get(data + 160, 8);
    value.elf.other_entries       = tb_symbol_protocol_get(data + 168, 8);
    value.elf.unsupported_entries = tb_symbol_protocol_get(data + 176, 8);
    if (tb_symbol_protocol_get(data + 184, 8) > SIZE_MAX)
        return false;
    value.dwarf.candidates = (size_t)tb_symbol_protocol_get(data + 184, 8);
    if (tb_symbol_protocol_get(data + 192, 8) > SIZE_MAX)
        return false;
    value.dwarf.definitions = (size_t)tb_symbol_protocol_get(data + 192, 8);
    if (tb_symbol_protocol_get(data + 200, 8) > SIZE_MAX)
        return false;
    value.dwarf.declarations = (size_t)tb_symbol_protocol_get(data + 200, 8);
    if (tb_symbol_protocol_get(data + 208, 8) > SIZE_MAX)
        return false;
    value.dwarf.functions = (size_t)tb_symbol_protocol_get(data + 208, 8);
    if (tb_symbol_protocol_get(data + 216, 8) > SIZE_MAX)
        return false;
    value.dwarf.nonlocal_data = (size_t)tb_symbol_protocol_get(data + 216, 8);
    if (tb_symbol_protocol_get(data + 224, 8) > SIZE_MAX)
        return false;
    value.dwarf.local_data = (size_t)tb_symbol_protocol_get(data + 224, 8);
    if (tb_symbol_protocol_get(data + 232, 8) > SIZE_MAX)
        return false;
    value.dwarf.inline_instances = (size_t)tb_symbol_protocol_get(data + 232, 8);
    if (tb_symbol_protocol_get(data + 240, 8) > SIZE_MAX)
        return false;
    value.dwarf.unsupported_records = (size_t)tb_symbol_protocol_get(data + 240, 8);
    if (tb_symbol_protocol_get(data + 248, 8) > SIZE_MAX)
        return false;
    value.dwarf.partial_names = (size_t)tb_symbol_protocol_get(data + 248, 8);
    if (tb_symbol_protocol_get(data + 256, 8) > SIZE_MAX)
        return false;
    value.dwarf.partial_sources = (size_t)tb_symbol_protocol_get(data + 256, 8);
    if (tb_symbol_protocol_get(data + 264, 8) > SIZE_MAX)
        return false;
    value.dwarf.source_derivations = (size_t)tb_symbol_protocol_get(data + 264, 8);
    if (tb_symbol_protocol_get(data + 272, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.scopes = (size_t)tb_symbol_protocol_get(data + 272, 8);
    if (tb_symbol_protocol_get(data + 280, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.unsupported_scopes = (size_t)tb_symbol_protocol_get(data + 280, 8);
    if (tb_symbol_protocol_get(data + 288, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.units = (size_t)tb_symbol_protocol_get(data + 288, 8);
    if (tb_symbol_protocol_get(data + 296, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.available_units = (size_t)tb_symbol_protocol_get(data + 296, 8);
    if (tb_symbol_protocol_get(data + 304, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.unsupported_units = (size_t)tb_symbol_protocol_get(data + 304, 8);
    if (tb_symbol_protocol_get(data + 312, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.dependent_units = (size_t)tb_symbol_protocol_get(data + 312, 8);
    if (tb_symbol_protocol_get(data + 320, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.abbreviations = (size_t)tb_symbol_protocol_get(data + 320, 8);
    if (tb_symbol_protocol_get(data + 328, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.dies = (size_t)tb_symbol_protocol_get(data + 328, 8);
    if (tb_symbol_protocol_get(data + 336, 8) > SIZE_MAX)
        return false;
    value.dwarf.sources.attributes = (size_t)tb_symbol_protocol_get(data + 336, 8);

    if (!value.handle || !value.process_generation ||
        !capture_valid(value.capture) || !profile(value.provenance) ||
        (value.origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY &&
         value.origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION)) {
        return false;
    }
    if (value.provenance == TB_SYMBOL_SEARCH_DWARF) {
        for (size_t i = 0; i < 11; ++i) {
            if (tb_symbol_protocol_get(data + 96 + i * 8U, 8))
                return false;
        }
        uint64_t roles[] = {value.dwarf.definitions, value.dwarf.declarations};
        uint64_t kinds[] = {value.dwarf.functions, value.dwarf.nonlocal_data};
        uint64_t candidates[] = {value.dwarf.definitions, value.dwarf.declarations,
                                 value.dwarf.local_data, value.dwarf.unsupported_records};
        uint64_t units[] = {value.dwarf.sources.available_units, value.dwarf.sources.unsupported_units,
                           value.dwarf.sources.dependent_units};
        if (!partition(value.records, roles, 2) || !partition(value.records, kinds, 2) ||
            !partition(value.dwarf.candidates, candidates, 4) ||
            !partition(value.dwarf.sources.units, units, 3) || value.dwarf.sources.dependent_units ||
            value.dwarf.sources.unsupported_scopes > value.dwarf.sources.scopes ||
            value.dwarf.partial_names > value.records || value.dwarf.partial_sources > value.records) {
            return false;
        }
    } else {
        for (size_t i = 11; i < 31; ++i) {
            if (tb_symbol_protocol_get(data + 96 + i * 8U, 8))
                return false;
        }
        uint64_t tables[] = {value.elf.validated_tables, value.elf.unsupported_tables};
        uint64_t entries[] = {value.elf.definitions, value.elf.undefined_entries, value.elf.special_entries,
                              value.elf.untyped_entries, value.elf.other_entries,
                              value.elf.unsupported_entries};
        if (value.records != value.elf.definitions || value.elf.tls_definitions > value.elf.definitions ||
            !partition(value.elf.selected_tables, tables, 2) ||
            !partition(value.elf.raw_entries, entries, 6)) {
            return false;
        }
    }

    *receipt = value;

    return true;
}


size_t tb_symbol_discovery_combined_size(TbSymbolDiscoveryWindow_t query, size_t count)
{
    size_t bytes = tb_symbol_discovery_window_size(query);
    size_t ceiling = TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES;
    if (!bytes || bytes > ceiling - 16 || count > (ceiling - 16 - bytes) / 8)
        return 0;

    return 16 + bytes + count * 8;
}


bool tb_symbol_discovery_combined_encode(TbSymbolDiscoveryWindow_t query, const uint64_t *handles,
    size_t count, void *output, size_t bytes)
{
    size_t expected = tb_symbol_discovery_combined_size(query, count);
    if (!expected || bytes != expected || !output || (count && !handles))
        return false;

    unsigned char *data = output;
    size_t nested = tb_symbol_discovery_window_size(query);
    tb_symbol_protocol_put(data, nested, 8);
    tb_symbol_protocol_put(data + 8, count, 8);
    if (!tb_symbol_discovery_window_encode(query, data + 16, nested))
        return false;
    for (size_t i = 0; i < count; ++i)
        tb_symbol_protocol_put(data + 16 + nested + i * 8, handles[i], 8);

    return true;
}
