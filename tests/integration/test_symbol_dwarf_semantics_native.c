#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_semantics.h"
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
    size_t names;
    CHECK(elf_getshdrstrndx(elf, &names) == 0);
    TbSymbolDwarfSourceSelection_t selections[16] = {0};
    size_t count = 0;
    uint64_t abbreviation = UINT64_MAX;
    Elf_Scn *section = NULL;
    while ((section = elf_nextscn(elf, section))) {
        GElf_Shdr header;
        CHECK(gelf_getshdr(section, &header));
        const char *name = elf_strptr(elf, names, header.sh_name);
        CHECK(name);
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
    size_t functions = 0;
    size_t nonlocal = 0;
    size_t local = 0;
    size_t declarations = 0;
    size_t instances = 0;
    size_t abstract = 0;
    size_t related = 0;
    for (size_t i = 0; i < coverage.units; ++i) {
        TbSymbolDwarfSourceView_t unit;
        CHECK(tb_symbol_dwarf_sources_unit(sources, i, &unit));
        for (uint64_t die = 0; die < unit.tree.count; ++die) {
            uint64_t tag = unit.tree.entries[die].tag;
            if (tag != 0x2e && tag != 0x34 && tag != 0x1d)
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
            TbSymbolDwarfSemanticStatus_e status = TB_SYMBOL_SEMANTIC_PENDING;
            for (unsigned turn = 0; turn < 100000 && status == TB_SYMBOL_SEMANTIC_PENDING; ++turn)
                status = tb_symbol_dwarf_semantics_step(semantics, 17);
            if (status != TB_SYMBOL_SEMANTIC_READY) {
                TbSymbolDwarfSemanticFailure_t failure = tb_symbol_dwarf_semantics_failure(semantics);
                fprintf(stderr, "%s unit=%zu DIE=%llu status=%u stage=%u graph=%u relation=%u\n",
                    path, i, (unsigned long long)die, (unsigned)status, (unsigned)failure.stage,
                    (unsigned)failure.graph_status, (unsigned)failure.graph.relation_status);
            }
            TbSymbolDwarfSemanticView_t semantic;
            CHECK(status == TB_SYMBOL_SEMANTIC_READY && tb_symbol_dwarf_semantics_view(semantics, &semantic));
            CHECK(semantic.selected.entry_index == die && semantic.entity.tag == tag);
            CHECK(semantic.capture.context == request.capture.context);
            CHECK(semantic.source.tree.entries == unit.tree.entries && semantic.scopes.node_count);
            if (semantic.role == TB_SYMBOL_ROLE_DECLARATION)
                ++declarations;
            if (tag == 0x2e)
                ++functions;
            if (tag == 0x34) {
                if (semantic.locality.value == TB_SYMBOL_SCOPE_NONLOCAL)
                    ++nonlocal;
                else
                    ++local;
            }
            if (tag == 0x1d) {
                CHECK(semantic.role == TB_SYMBOL_ROLE_INLINE_INSTANCE &&
                      semantic.inline_scope.selected_concrete);
                ++instances;
            }
            if (semantic.inline_scope.selected_abstract)
                ++abstract;
            if (semantic.scopes.nodes[0].relationships.count > 1)
                ++related;
            unsigned cleanup = 0;
            while (!tb_symbol_dwarf_semantics_discard(semantics))
                CHECK(++cleanup < 1000);
            CHECK(budget.used == before);
        }
    }
    CHECK(functions && declarations && local && related);
    if (!types)
        CHECK(nonlocal && instances && abstract);
    printf("%s: functions=%zu declarations=%zu nonlocal-data=%zu local-data=%zu "
           "inline=%zu abstract=%zu related=%zu\n",
           path, functions, declarations, nonlocal, local, instances, abstract, related);
    unsigned calls = 0;
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++calls < 10000);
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
