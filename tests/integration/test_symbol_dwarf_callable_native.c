#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_callable.h"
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
    size_t instance = 0;
    size_t static_members = 0;
    size_t main_seen = 0;
    Elf *oracle = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(oracle);
    for (size_t i = 0; i < coverage.units; ++i) {
        TbSymbolDwarfSourceView_t unit;
        CHECK(tb_symbol_dwarf_sources_unit(sources, i, &unit));
        for (uint64_t die = 0; die < unit.tree.count; ++die) {
            uint64_t tag = unit.tree.entries[die].tag;
            if (tag != 0x2e && tag != 0x1d)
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
            TbSymbolDwarfCallableRequest_t callable_request = {
                .type = {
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
                },
                .parameters           = 1024,
                .relationship_records = 4096,
                .signature_bytes      = 1024 * 1024
            };
            TbSymbolDwarfCallable_t *callable = tb_symbol_dwarf_callable_create(callable_request, &budget);
            CHECK(callable);
            TbSymbolDwarfCallableStatus_e status = TB_SYMBOL_DWARF_CALLABLE_PENDING;
            unsigned turns = 0;
            while (status == TB_SYMBOL_DWARF_CALLABLE_PENDING) {
                CHECK(++turns < 1000000);
                status = tb_symbol_dwarf_callable_step(callable, 257);
            }
            if (status != TB_SYMBOL_DWARF_CALLABLE_READY && status != TB_SYMBOL_DWARF_CALLABLE_PARTIAL &&
                status != TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED) {
                TbSymbolDwarfCallableFailure_t failure = tb_symbol_dwarf_callable_failure(callable);
                fprintf(stderr, "%s unit=%zu die=%llu callable=%u stage=%u recipe=%u param=%zu field=%llu\n",
                    path, i, (unsigned long long)die, (unsigned)status, (unsigned)failure.stage,
                    (unsigned)failure.recipe.status, failure.recipe.parameter_index,
                    (unsigned long long)failure.need.field);
            }
            TbSymbolDwarfCallableView_t value;
            if (status == TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED) {
                CHECK(!tb_symbol_dwarf_callable_view(callable, &value));
                ++unsupported;
            } else {
                CHECK((status == TB_SYMBOL_DWARF_CALLABLE_READY ||
                       status == TB_SYMBOL_DWARF_CALLABLE_PARTIAL) &&
                    tb_symbol_dwarf_callable_view(callable, &value));
                CHECK(value.names.selected.entry_index == die && value.signature.available);
                CHECK(value.signature.text.bytes &&
                    value.signature.text.bytes <= callable_request.signature_bytes);
                CHECK(value.signature.text.bytes >= value.names.qualified.text.bytes &&
                    memcmp(value.signature.text.data, value.names.qualified.text.data,
                        value.names.qualified.text.bytes) == 0);
                CHECK((status == TB_SYMBOL_DWARF_CALLABLE_READY) == (value.recipe.reasons == 0));
                if (value.names.name.available)
                    raw_name(oracle, value.names.name_provenance.facts[0].text.text, value.names.name.text);
                if (equal(value.names.qualified, "main")) {
                    CHECK(equal(value.signature, value.recipe.reasons ?
                        "main() -> int; member=ordinary [partial]" : "main() -> int; member=ordinary"));
                    ++main_seen;
                }
                if (value.recipe.member == TB_SYMBOL_CALLABLE_INSTANCE_MEMBER) {
                    CHECK(value.recipe.object_parameter < value.recipe.parameter_count &&
                        value.recipe.parameters[value.recipe.object_parameter].kind ==
                            TB_SYMBOL_CALLABLE_OBJECT_PARAMETER);
                    ++instance;
                }
                if (value.recipe.member == TB_SYMBOL_CALLABLE_STATIC_MEMBER)
                    ++static_members;
                if (status == TB_SYMBOL_DWARF_CALLABLE_PARTIAL)
                    ++partial;
                else
                    ++ready;
            }
            while (!tb_symbol_dwarf_callable_discard(callable))
                CHECK(++turns < 2000000);
            CHECK(budget.used == semantic_charge);
            unsigned cleanup = 0;
            while (!tb_symbol_dwarf_semantics_discard(semantics))
                CHECK(++cleanup < 100000);
            CHECK(budget.used == before);
        }
    }
    CHECK(ready && partial && main_seen == 1 && elf_end(oracle) == 0);
    if (!types)
        CHECK(instance);
    else
        CHECK(static_members);
    printf("%s: ready=%zu partial=%zu unsupported=%zu instance=%zu static=%zu\n",
        path, ready, partial, unsupported, instance, static_members);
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
