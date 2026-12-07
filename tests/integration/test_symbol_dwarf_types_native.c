#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_types.h"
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


static bool equal(TbSymbolIndexText_t text, const char *expected)
{
    size_t length = strlen(expected);
    return text.available && text.text.bytes == length &&
        (!length || memcmp(text.text.data, expected, length) == 0);
}


static void raw_name(Elf *elf, TbSymbolStringView_t source, TbSymbolMatchText_t actual)
{
    Elf_Data *section = elf_getdata(elf_getscn(elf, source.section_index), NULL);
    CHECK(section && section->d_buf && source.offset < section->d_size);
    const unsigned char *data = (const unsigned char *)section->d_buf + source.offset;
    size_t available = section->d_size - (size_t)source.offset;
    const unsigned char *end = memchr(data, 0, available);
    CHECK(end && (size_t)(end - data) == actual.bytes);
    CHECK(!actual.bytes || memcmp(data, actual.data, actual.bytes) == 0);
}


static void check_fixture(const char *path, bool types)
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
    (void)types;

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
    Elf_Scn *section = NULL;
    while ((section = elf_nextscn(elf, section))) {
        GElf_Shdr header;
        CHECK(gelf_getshdr(section, &header));
        const char *name = elf_strptr(elf, section_names, header.sh_name);
        CHECK(name);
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
    size_t ready = 0;
    size_t partial = 0;
    size_t unsupported = 0;
    size_t references_found = 0;
    size_t references_absent = 0;
    size_t integers = 0;
    size_t signatures = 0;
    Elf *oracle = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(oracle);
    for (size_t i = 0; i < coverage.units; ++i) {
        TbSymbolDwarfSourceView_t unit;
        CHECK(tb_symbol_dwarf_sources_unit(sources, i, &unit));
        for (uint64_t die = 0; die < unit.tree.count; ++die) {
            uint64_t tag = unit.tree.entries[die].tag;
            bool type_tag = tag == 0x24 || tag == 0x16 || tag == 0x13 || tag == 0x02 || tag == 0x04 ||
                tag == 0x0f || tag == 0x10 || tag == 0x42 || tag == 0x26 || tag == 0x35 || tag == 0x37 ||
                tag == 0x01 || tag == 0x15;
            if (!type_tag && tag != 0x2e && tag != 0x34 && tag != 0x05 && tag != 0x1d)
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
            for (unsigned field = 0; field < 2; ++field) {
                TbSymbolDwarfReferencesRequest_t reference_request = {
                    .sources           = sources,
                    .semantics         = semantics,
                    .associations      = associations,
                    .association_count = count,
                    .field             = field ? TB_SYMBOL_INHERIT_OBJECT_POINTER : TB_SYMBOL_INHERIT_TYPE
                };
                TbSymbolDwarfReferences_t *references =
                    tb_symbol_dwarf_references_create(reference_request, &budget);
                CHECK(references);
                TbSymbolDwarfReferencesStatus_e result = TB_SYMBOL_DWARF_REFERENCES_PENDING;
                unsigned turns = 0;
                while (result == TB_SYMBOL_DWARF_REFERENCES_PENDING) {
                    CHECK(++turns < 100000);
                    result = tb_symbol_dwarf_references_step(references, 17);
                }
                if (result != TB_SYMBOL_DWARF_REFERENCES_FOUND &&
                    result != TB_SYMBOL_DWARF_REFERENCES_ABSENT) {
                    TbSymbolDwarfReferencesFailure_t failure = tb_symbol_dwarf_references_failure(references);
                    fprintf(stderr, "%s unit=%zu die=%llu reference=%u stage=%u raw=%u\n", path, i,
                        (unsigned long long)die, (unsigned)result, (unsigned)failure.stage,
                        (unsigned)failure.reference_status);
                }
                TbSymbolInheritedReferenceView_t reference;
                CHECK((result == TB_SYMBOL_DWARF_REFERENCES_FOUND ||
                       result == TB_SYMBOL_DWARF_REFERENCES_ABSENT) &&
                    tb_symbol_dwarf_references_view(references, &reference));
                CHECK(reference.selected.entry_index == die && reference.name == reference_request.field);
                CHECK((reference.count != 0) == (result == TB_SYMBOL_DWARF_REFERENCES_FOUND));
                if (reference.count)
                    ++references_found;
                else
                    ++references_absent;
                for (size_t fact = 0; fact < reference.count; ++fact) {
                    if (reference.facts[fact].reference.kind == TB_SYMBOL_REFERENCE_SIGNATURE)
                        ++signatures;
                    TbSymbolDwarfSourceLookup_t lookup;
                    CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources,
                        reference.facts[fact].target) ==
                        TB_SYMBOL_REFERENCE_PENDING);
                    TbSymbolReferenceStatus_e found = TB_SYMBOL_REFERENCE_PENDING;
                    while (found == TB_SYMBOL_REFERENCE_PENDING)
                        found = tb_symbol_dwarf_source_lookup_step(&lookup, 17);
                    CHECK(found == TB_SYMBOL_REFERENCE_FOUND);
                }
                tb_symbol_dwarf_references_destroy(references);
                CHECK(budget.used == semantic_charge);
            }
            if (type_tag) {
                TbSymbolDwarfTypeRequest_t type_request = {
                    .names = {
                        .sources             = sources,
                        .semantics           = semantics,
                        .directory           = view,
                        .string_section      = strings,
                        .line_string_section = line_strings,
                        .offset_section      = offsets,
                        .descriptor          = descriptor,
                        .text_bytes          = 1024 * 1024
                    },
                    .associations      = associations,
                    .association_count = count,
                    .limits            = semantic_request.limits,
                    .nodes             = 64
                };
                TbSymbolDwarfType_t *type = tb_symbol_dwarf_type_create(type_request, &budget);
                CHECK(type);
                TbSymbolDwarfTypeStatus_e result = TB_SYMBOL_DWARF_TYPE_PENDING;
                unsigned turns = 0;
                while (result == TB_SYMBOL_DWARF_TYPE_PENDING) {
                    CHECK(++turns < 100000);
                    result = tb_symbol_dwarf_type_step(type, 257);
                }
                if (result != TB_SYMBOL_DWARF_TYPE_READY && result != TB_SYMBOL_DWARF_TYPE_PARTIAL &&
                    result != TB_SYMBOL_DWARF_TYPE_UNSUPPORTED) {
                    TbSymbolDwarfTypeFailure_t failure = tb_symbol_dwarf_type_failure(type);
                    fprintf(stderr, "%s unit=%zu die=%llu type=%u stage=%u recipe=%u\n", path, i,
                        (unsigned long long)die, (unsigned)result, (unsigned)failure.stage,
                        (unsigned)failure.recipe.status);
                }
                TbSymbolDwarfTypeView_t value;
                if (result == TB_SYMBOL_DWARF_TYPE_UNSUPPORTED) {
                    CHECK(!tb_symbol_dwarf_type_view(type, &value));
                    ++unsupported;
                } else {
                    CHECK((result == TB_SYMBOL_DWARF_TYPE_READY || result == TB_SYMBOL_DWARF_TYPE_PARTIAL) &&
                        tb_symbol_dwarf_type_view(type, &value));
                    CHECK(value.recipe.selected.entry_index == die &&
                        value.recipe.selected.record_offset == unit.tree.entries[die].offset);
                    if (result == TB_SYMBOL_DWARF_TYPE_READY) {
                        ++ready;
                        CHECK(value.recipe.complete && value.leaf_available &&
                            value.leaf.qualified.available);
                        if (value.leaf.name.available)
                            raw_name(oracle, value.leaf.name_provenance.facts[0].text.text,
                                value.leaf.name.text);
                        if (equal(value.leaf.qualified, "int"))
                            ++integers;
                    } else {
                        CHECK(!value.recipe.complete && !value.leaf_available);
                        ++partial;
                    }
                }
                while (!tb_symbol_dwarf_type_discard(type))
                    CHECK(++turns < 200000);
                CHECK(budget.used == semantic_charge);
            }
            unsigned cleanup = 0;
            while (!tb_symbol_dwarf_semantics_discard(semantics))
                CHECK(++cleanup < 100000);
            CHECK(budget.used == before);
        }
    }
    CHECK(ready && integers && references_found && references_absent && elf_end(oracle) == 0);
    printf("%s: types-ready=%zu partial=%zu unsupported=%zu references-found=%zu absent=%zu signatures=%zu\n",
        path, ready, partial, unsupported, references_found, references_absent, signatures);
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
        check_fixture(argv[i], i == 3);
    return 0;
}
