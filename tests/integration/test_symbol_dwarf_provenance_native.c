#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_provenance.h"
#include "symbol/source_locations.h"
#include "symbol/source_locations_wire.h"
#include "symbol/protocol.h"
#include "../support/check.h"

#include <fcntl.h>
#include <gelf.h>
#include <libelf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int frozen(const char *path, char *temporary)
{
    int input = open(path, O_RDONLY | O_CLOEXEC);
    int writer = mkstemp(temporary);
    CHECK(input >= 0 && writer >= 0);
    unsigned char bytes[4096];
    ssize_t count;
    while ((count = read(input, bytes, sizeof(bytes))) > 0)
        CHECK(write(writer, bytes, (size_t)count) == count);
    CHECK(count == 0 && close(input) == 0 && fchmod(writer, 0400) == 0 && close(writer) == 0);
    int descriptor = open(temporary, O_RDONLY | O_CLOEXEC);
    CHECK(descriptor >= 0);
    return descriptor;
}


static void check_recorded_suffix(Elf *elf, TbSymbolSourceTextRef_t source, TbSymbolSourcePathView_t path)
{
    CHECK(source.status == TB_SYMBOL_SOURCE_TEXT_READY);
    Elf_Data *data = elf_getdata(elf_getscn(elf, source.selection.section_index), NULL);
    CHECK(data && data->d_buf && source.selection.offset < source.selection.end_offset &&
        source.selection.end_offset <= data->d_size);
    const unsigned char *bytes = (const unsigned char *)data->d_buf + source.selection.offset;
    size_t capacity = (size_t)(source.selection.end_offset - source.selection.offset);
    const unsigned char *end = memchr(bytes, 0, capacity);
    CHECK(end);
    size_t length = (size_t)(end - bytes);
    CHECK(length && path.recorded_bytes >= length &&
        memcmp(path.recorded + path.recorded_bytes - length, bytes, length) == 0);
}


static void compiled_wire(TbSymbolSourceLocationsView_t view)
{
    size_t bytes = tb_symbol_source_result_size(view);
    CHECK(bytes);
    unsigned char *packet = malloc(bytes);
    unsigned char *copy = malloc(bytes);
    CHECK(packet && copy && tb_symbol_source_result_encode(view, packet, bytes));
    TbSymbolCompiledLocation_t rows[TB_SYMBOL_SOURCE_COMPILED_LIMIT];
    TbSymbolSourceLocationsView_t decoded = {0};
    CHECK(tb_symbol_source_result_decode((TbSymbolMatchText_t) {
        .data = packet,
        .bytes = bytes
    }, rows, TB_SYMBOL_SOURCE_COMPILED_LIMIT, &decoded));
    CHECK(decoded.count == view.count && decoded.line == view.line &&
        tb_symbol_record_equal(&decoded.source.source_record, &view.source.source_record) &&
        strcmp(decoded.source.path, view.source.path) == 0);
    CHECK(tb_symbol_source_result_encode(decoded, copy, bytes) && memcmp(copy, packet, bytes) == 0);

    for (size_t length = 0; length < bytes; ++length) {
        CHECK(!tb_symbol_source_result_decode((TbSymbolMatchText_t) {
            .data = packet,
            .bytes = length
        }, rows, TB_SYMBOL_SOURCE_COMPILED_LIMIT, &decoded));
        CHECK(decoded.count == view.count && rows[0].row == view.locations[0].row);
    }
    CHECK(!tb_symbol_source_result_decode((TbSymbolMatchText_t) {
        .data = packet,
        .bytes = bytes
    }, rows, view.count - 1, &decoded));
    size_t last = bytes - TB_SYMBOL_SOURCE_ROW_BYTES;
    tb_symbol_protocol_put(packet + last + 24, 1, 8);
    rows[0].row = UINT64_MAX;
    CHECK(!tb_symbol_source_result_decode((TbSymbolMatchText_t) {
        .data = packet,
        .bytes = bytes
    }, rows, TB_SYMBOL_SOURCE_COMPILED_LIMIT, &decoded));
    CHECK(rows[0].row == UINT64_MAX && decoded.count == view.count);
    free(copy);
    free(packet);

    /* Request framing is independent of BUILD grammar, validated by discovery. */
    unsigned char recipe[TB_SYMBOL_DISCOVERY_BUILD_BYTES] = {0};
    TbSymbolSourceLocationsEnvelope_t request = {
        .source   = view.source,
        .line     = view.requested_line,
        .capacity = TB_SYMBOL_SOURCE_COMPILED_LIMIT,
        .recipe   = {
            .data  = recipe,
            .bytes = sizeof(recipe)
        }
    };
    bytes = tb_symbol_source_request_size(request);
    packet = malloc(bytes);
    CHECK(packet && tb_symbol_source_request_encode(request, packet, bytes));
    TbSymbolSourceLocationsEnvelope_t imported;
    CHECK(tb_symbol_source_request_decode((TbSymbolMatchText_t) {
        .data = packet,
        .bytes = bytes
    }, &imported));
    CHECK(imported.line == request.line && imported.capacity == request.capacity &&
        strcmp(imported.source.path, request.source.path) == 0 &&
        memcmp(imported.recipe.data, recipe, sizeof(recipe)) == 0);
    for (size_t length = 0; length < bytes; ++length)
        CHECK(!tb_symbol_source_request_decode((TbSymbolMatchText_t) {
            .data = packet,
            .bytes = length
        }, &imported));
    tb_symbol_protocol_put(packet + 112, TB_SYMBOL_SOURCE_COMPILED_LIMIT + 1, 8);
    CHECK(!tb_symbol_source_request_decode((TbSymbolMatchText_t) {
        .data = packet,
        .bytes = bytes
    }, &imported));
    free(packet);
}


static bool compiled_locations(TbSymbolSourceLocationsRequest_t request,
    TbSymbolDwarfLineView_t program, uint64_t file, TbSymbolBudget_t *budget)
{
    uint64_t line = 0;
    for (size_t i = 0; i < program.program.row_count; ++i) {
        TbSymbolLineRow_t row = program.program.rows[i];
        if (!row.end_sequence && row.file == file && row.line && (!line || row.line < line))
            line = row.line;
    }
    size_t expected = 0;
    for (size_t i = 0; i < program.program.row_count; ++i) {
        TbSymbolLineRow_t row = program.program.rows[i];
        if (line && !row.end_sequence && row.file == file && row.line == line)
            ++expected;
    }
    CHECK(expected <= request.capacity);
    size_t before = budget->used;
    TbSymbolSourceLocations_t *locations = tb_symbol_source_locations_create(request, budget);
    CHECK(locations);
    TbSymbolSourceLocationsView_t view;
    CHECK(!tb_symbol_source_locations_view(locations, &view));
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    unsigned steps = 0;
    while (outcome == TB_SYMBOL_PENDING) {
        CHECK(++steps < 1000000);
        outcome = tb_symbol_source_locations_step(locations, 257);
    }
    if (!expected) {
        CHECK(outcome == TB_SYMBOL_UNSUPPORTED && !tb_symbol_source_locations_view(locations, &view));
        while (!tb_symbol_source_locations_discard(locations))
            CHECK(++steps < 2000000);
        CHECK(budget->used == before);
        return false;
    }
    if (outcome != TB_SYMBOL_SUCCESS)
        fprintf(stderr, "Compiled source outcome %u at %s; expected line %llu rows %zu\n",
            outcome, request.source.path, (unsigned long long)line, expected);
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_source_locations_view(locations, &view));
    CHECK(view.line == line && view.requested_line == 1 && view.count == expected);
    compiled_wire(view);
    size_t match = 0;
    for (size_t i = 0; i < program.program.row_count; ++i) {
        TbSymbolLineRow_t row = program.program.rows[i];
        if (row.end_sequence || row.file != file || row.line != line)
            continue;
        CHECK(match < view.count && view.locations[match].row == i &&
            view.locations[match].address == row.address && !view.locations[match].operation);
        uint64_t section = view.locations[match].section;
        CHECK(section < request.directory.count);
        TbSymbolElfSection_t header = request.directory.entries[section].header;
        CHECK(row.address >= header.address && row.address - header.address < header.bytes);
        ++match;
    }
    CHECK(match == expected);
    while (!tb_symbol_source_locations_discard(locations))
        CHECK(++steps < 2000000);
    CHECK(budget->used == before);

    if (expected > 1) {
        request.capacity = expected - 1;
        locations = tb_symbol_source_locations_create(request, budget);
        CHECK(locations);
        outcome = TB_SYMBOL_PENDING;
        while (outcome == TB_SYMBOL_PENDING)
            outcome = tb_symbol_source_locations_step(locations, 65536);
        CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE && !tb_symbol_source_locations_view(locations, &view));
        while (!tb_symbol_source_locations_discard(locations))
            CHECK(++steps < 3000000);
        CHECK(budget->used == before);
    }
    char mismatched[4096];
    CHECK(strlen(request.source.path) < sizeof(mismatched));
    (void)snprintf(mismatched, sizeof(mismatched), "%s", request.source.path);
    mismatched[0] = mismatched[0] == '/' ? 'x' : '/';
    request.source.path = mismatched;
    locations = tb_symbol_source_locations_create(request, budget);
    CHECK(locations);
    outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_source_locations_step(locations, 64);
    CHECK(outcome == TB_SYMBOL_UNSUPPORTED && !tb_symbol_source_locations_view(locations, &view));
    while (!tb_symbol_source_locations_discard(locations))
        CHECK(++steps < 4000000);
    CHECK(budget->used == before);
    printf("Compiled source: complete physical row set %zu; nearest proposal %llu; wrong path rejected\n",
        expected, (unsigned long long)line);
    return true;
}


static void check_fixture(const char *path)
{
    char temporary[] = "/tmp/tb-dwarf-inventory-XXXXXX";
    int descriptor = frozen(path, temporary);
    struct stat info;
    CHECK(fstat(descriptor, &info) == 0);
    TbSymbolStorageInfo_t backing = {
        .key = {
            .device = (uint64_t)info.st_dev,
            .inode  = (uint64_t)info.st_ino
        },
        .bytes = (uint64_t)info.st_size
    };
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, descriptor, &budget);
    CHECK(directory);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_sections_step(directory, 257);
    TbSymbolSectionsView_t view;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(directory, &view));
    size_t baseline = budget.used;

    /* libelf supplies explicit test section roles, not production discovery. */
    Elf *elf = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(elf);
    size_t section_names;
    CHECK(elf_getshdrstrndx(elf, &section_names) == 0);
    TbSymbolDwarfSourceSelection_t selections[16] = {0};
    size_t count = 0;
    uint64_t abbreviation = UINT64_MAX;
    uint64_t strings      = UINT64_MAX;
    uint64_t line_strings = UINT64_MAX;
    uint64_t offsets      = UINT64_MAX;
    uint64_t line_section = UINT64_MAX;
    Elf_Scn *section = NULL;
    while ((section = elf_nextscn(elf, section))) {
        GElf_Shdr header;
        CHECK(gelf_getshdr(section, &header));
        const char *name = elf_strptr(elf, section_names, header.sh_name);
        CHECK(name);
        if (strcmp(name, ".debug_line") == 0)
            line_section = elf_ndxscn(section);
        if (strcmp(name, ".debug_str") == 0) {
            CHECK(strings == UINT64_MAX);
            strings = elf_ndxscn(section);
        }
        if (strcmp(name, ".debug_line_str") == 0) {
            CHECK(line_strings == UINT64_MAX);
            line_strings = elf_ndxscn(section);
        }
        if (strcmp(name, ".debug_str_offsets") == 0) {
            CHECK(offsets == UINT64_MAX);
            offsets = elf_ndxscn(section);
        }
        if (strcmp(name, ".debug_abbrev") == 0) {
            CHECK(abbreviation == UINT64_MAX);
            abbreviation = elf_ndxscn(section);
        }
        if (strcmp(name, ".debug_info") == 0 || strcmp(name, ".debug_types") == 0) {
            CHECK(count < sizeof(selections) / sizeof(*selections));
            selections[count++] = (TbSymbolDwarfSourceSelection_t) {
                .section_index = elf_ndxscn(section),
                .kind = strcmp(name, ".debug_info") == 0 ?
                    TB_SYMBOL_DWARF_INFO : TB_SYMBOL_DWARF_TYPES
            };
        }
    }
    CHECK(count && abbreviation != UINT64_MAX);
    for (size_t i = 0; i < count; ++i)
        selections[i].abbrev_section = abbreviation;
    CHECK(elf_end(elf) == 0);

    TbSymbolDwarfSourcesRequest_t request = {
        .capture = {
            .context          = 7,
            .revision         = 3,
            .content          = 2,
            .content_revision = 1,
            .slot             = 1,
            .backing          = backing
        },
        .directory  = view,
        .selections = selections,
        .count      = count,
        .descriptor = descriptor,
        .limits = {
            .scopes        = 16,
            .units         = 128,
            .abbreviations = 128,
            .dies          = 100000,
            .attributes    = 500000
        }
    };
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(request, &budget);
    CHECK(sources);
    outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 1000000 && outcome == TB_SYMBOL_PENDING; ++i)
        outcome = tb_symbol_dwarf_sources_step(sources, 257);
    TbSymbolDwarfSourceCoverage_t coverage;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_dwarf_sources_coverage(sources, &coverage));
    CHECK(coverage.units > 1 && coverage.available_units == coverage.units);
    CHECK(!coverage.unsupported_scopes && !coverage.unsupported_units && !coverage.dependent_units);
    TbSymbolDwarfInfoAssociation_t associations[16] = {0};
    size_t info_scope = SIZE_MAX;
    for (size_t i = 0; i < count; ++i) {
        if (selections[i].kind == TB_SYMBOL_DWARF_INFO) {
            CHECK(info_scope == SIZE_MAX);
            info_scope = i;
        }
    }
    CHECK(info_scope != SIZE_MAX);
    for (size_t i = 0; i < count; ++i) {
        associations[i] = (TbSymbolDwarfInfoAssociation_t) {
            .source_scope = i,
            .info_scope   = info_scope
        };
    }
    bool compiled_checked = false;
    size_t ready = 0;
    size_t partial = 0;
    size_t absent = 0;
    size_t paths = 0;
    size_t inherited = 0;
    Elf *oracle = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(oracle);
    for (size_t i = 0; i < coverage.units; ++i) {
        TbSymbolDwarfSourceView_t unit;
        CHECK(tb_symbol_dwarf_sources_unit(sources, i, &unit));
        for (uint64_t die = 0; die < unit.tree.count; ++die) {
            uint64_t tag = unit.tree.entries[die].tag;
            if (tag != 0x2e && tag != 0x1d && tag != 0x34)
                continue;
            size_t before = budget.used;
            TbSymbolDwarfSemanticsRequest_t semantic_request = {
                .sources = sources,
                .selected = {
                    .backing       = backing,
                    .section_index = unit.units.section_index,
                    .unit_offset   = unit.tree.unit_offset,
                    .record_offset = unit.tree.entries[die].offset,
                    .entry_index   = UINT64_MAX
                },
                .associations      = associations,
                .association_count = count,
                .limits = {
                    .scope_nodes        = 64,
                    .scope_edges        = 256,
                    .relationship_nodes = 64,
                    .inline_facts       = 64
                }
            };
            TbSymbolDwarfSemantics_t *semantics = tb_symbol_dwarf_semantics_create(semantic_request, &budget);
            CHECK(semantics);
            TbSymbolDwarfSemanticStatus_e semantic_status = TB_SYMBOL_SEMANTIC_PENDING;
            while (semantic_status == TB_SYMBOL_SEMANTIC_PENDING)
                semantic_status = tb_symbol_dwarf_semantics_step(semantics, 17);
            CHECK(semantic_status == TB_SYMBOL_SEMANTIC_READY);
            size_t semantic_charge = budget.used;
            TbSymbolDwarfProvenanceRequest_t source_request = {
                .metadata = {
                    .sources             = sources,
                    .semantics           = semantics,
                    .directory           = view,
                    .string_section      = strings,
                    .line_string_section = line_strings,
                    .offset_section      = offsets,
                    .descriptor          = descriptor,
                    .text_bytes          = 1024 * 1024
                },
                .line_section = line_section,
                .line_entries = 4096,
                .line_fields  = 16384,
                .line_rows    = 16384,
                .line_files   = 1024,
                .path_bytes   = 8192
            };
            TbSymbolDwarfProvenance_t *source = tb_symbol_dwarf_provenance_create(source_request, &budget);
            CHECK(source);
            TbSymbolDwarfProvenanceStatus_e status = TB_SYMBOL_PROVENANCE_PENDING;
            unsigned turns = 0;
            while (status == TB_SYMBOL_PROVENANCE_PENDING) {
                CHECK(++turns < 1000000);
                status = tb_symbol_dwarf_provenance_step(source, 257);
            }
            if (status != TB_SYMBOL_PROVENANCE_READY && status != TB_SYMBOL_PROVENANCE_PARTIAL &&
                status != TB_SYMBOL_PROVENANCE_ABSENT) {
                TbSymbolDwarfProvenanceFailure_t failure = tb_symbol_dwarf_provenance_failure(source);
                fprintf(stderr, "%s unit=%zu die=%llu provenance=%u stage=%u node=%zu field=%u offset=%llu\n",
                    path, i, (unsigned long long)die, (unsigned)status, (unsigned)failure.stage,
                    failure.node, failure.field, (unsigned long long)failure.line.offset);
            }
            TbSymbolDwarfProvenanceView_t value;
            CHECK(tb_symbol_dwarf_provenance_view(source, &value));
            CHECK(value.selected.record_offset == unit.tree.entries[die].offset);
            for (size_t k = 0; k < value.candidates; ++k) {
                TbSymbolDwarfProvenanceCandidate_t candidate;
                CHECK(tb_symbol_dwarf_provenance_candidate(source, k, &candidate));
                if (candidate.owner.record_offset != value.selected.record_offset ||
                    candidate.owner.unit_offset != value.selected.unit_offset)
                    ++inherited;
                if (!candidate.context_available)
                    continue;
                for (size_t j = 0; j < candidate.context.count; ++j) {
                    TbSymbolSourcePathView_t candidate_path = candidate.context.candidates[j].path;
                    check_recorded_suffix(oracle, candidate.file.path, candidate_path);
                    CHECK(candidate_path.recorded && candidate_path.recorded_bytes);
                    CHECK(candidate_path.recorded[candidate_path.recorded_bytes] == 0);
                    CHECK(strstr((const char *)candidate_path.recorded, "tests/fixtures/native/symbols/"));
                    ++paths;
                    TbSymbolDwarfLineView_t program;
                    if (!compiled_checked && candidate.file_available &&
                        candidate.context.candidates[j].status == TB_SYMBOL_SOURCE_PATH_COMPLETE &&
                        tb_symbol_dwarf_provenance_program(source, k, &program)) {
                        compiled_checked = compiled_locations((TbSymbolSourceLocationsRequest_t) {
                            .recipe = {
                                .capture           = request.capture,
                                .sources           = request.limits,
                                .semantics         = semantic_request.limits,
                                .string_section    = strings,
                                .line_string_section = line_strings,
                                .offset_section    = offsets,
                                .line_section      = line_section,
                                .text_bytes        = source_request.metadata.text_bytes,
                                .line_entries      = source_request.line_entries,
                                .line_fields       = source_request.line_fields,
                                .line_rows         = source_request.line_rows,
                                .line_files        = source_request.line_files,
                                .path_bytes        = source_request.path_bytes,
                                .associations      = associations,
                                .association_count = count
                            },
                            .directory  = view,
                            .sources    = sources,
                            .source     = {
                                .record = {
                                    .content_id    = request.capture.content,
                                    .kind          = TB_SYMBOL_RECORD_DIE,
                                    .section_index = semantic_request.selected.section_index,
                                    .unit_offset   = semantic_request.selected.unit_offset,
                                    .record_offset = semantic_request.selected.record_offset
                                },
                                .source_record = {
                                    .content_id    = request.capture.content,
                                    .kind          = TB_SYMBOL_RECORD_DIE,
                                    .section_index = candidate.owner.section_index,
                                    .unit_offset   = candidate.owner.unit_offset,
                                    .record_offset = candidate.owner.record_offset
                                },
                                .kind = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
                                .path = (const char *)candidate_path.recorded,
                                .source_derivation = j
                            },
                            .line       = 1,
                            .capacity   = 256,
                            .descriptor = descriptor
                        }, program, candidate.file.file_index, &budget);
                    }
                }
            }
            if (status == TB_SYMBOL_PROVENANCE_READY)
                ++ready;
            else if (status == TB_SYMBOL_PROVENANCE_PARTIAL)
                ++partial;
            else
                ++absent;
            while (!tb_symbol_dwarf_provenance_discard(source))
                CHECK(++turns < 2000000);
            CHECK(budget.used == semantic_charge);
            unsigned cleanup = 0;
            while (!tb_symbol_dwarf_semantics_discard(semantics))
                CHECK(++cleanup < 100000);
            CHECK(budget.used == before);
        }
    }
    CHECK(ready && paths && compiled_checked && elf_end(oracle) == 0);
    printf("%s: ready=%zu partial=%zu absent=%zu paths=%zu inherited=%zu\n",
        path, ready, partial, absent, paths, inherited);
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 10000);
    CHECK(budget.used == baseline);
    tb_symbol_sections_destroy(directory);
    CHECK(budget.used == 0 && close(descriptor) == 0 && unlink(temporary) == 0);
}


int main(int argc, char **argv)
{
    CHECK(argc == 4 && elf_version(EV_CURRENT) != EV_NONE);
    for (int i = 1; i < argc; ++i)
        check_fixture(argv[i]);
    return 0;
}
