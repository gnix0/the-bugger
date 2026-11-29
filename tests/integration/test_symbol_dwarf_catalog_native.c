#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_catalog.h"
#include "symbol/window.h"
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
    size_t bytes = strlen(expected);
    return text.available && text.text.bytes == bytes &&
        (!bytes || memcmp(text.text.data, expected, bytes) == 0);
}


static TbSymbolPattern_t *pattern(const char *input, TbSymbolBudget_t *budget)
{
    TbSymbolPattern_t *value = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .text = {
            .data  = (const unsigned char *)input,
            .bytes = strlen(input)
        },
        .mode = TB_SYMBOL_MATCH_SUBSTRING
    }, budget);
    CHECK(value);
    TbSymbolOutcome_e status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING)
        status = tb_symbol_pattern_step(value, 17);
    CHECK(status == TB_SYMBOL_SUCCESS);
    return value;
}


static size_t query(TbSymbolIndex_t *index, const char *name, const char *path, TbSymbolBudget_t *budget)
{
    size_t before = budget->used;
    TbSymbolPattern_t *names = pattern(name, budget);
    TbSymbolPattern_t *paths = path ? pattern(path, budget) : NULL;
    TbSymbolSearchRequest_t request;
    tb_symbol_search_defaults(&request);
    request.name = names;
    request.source_path = paths;
    TbSymbolSearch_t *search = tb_symbol_search_create(index, request, budget);
    CHECK(search);
    TbSymbolOutcome_e status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING)
        status = tb_symbol_search_step(search, 37);
    CHECK(status == TB_SYMBOL_SUCCESS);
    size_t count = tb_symbol_search_count(search);
    TbSymbolWindow_t *window = tb_symbol_window_build(search, (TbSymbolWorkIdentity_t) {
        .request    = 5,
        .consumer   = 1,
        .revision   = 1,
        .generation = 1
    }, 0, budget);
    CHECK(window);
    status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING)
        status = tb_symbol_window_step(window);
    CHECK(status == TB_SYMBOL_SUCCESS);
    for (size_t i = 0; i < count && i < TB_SYMBOL_WINDOW_ROWS; ++i) {
        TbSymbolWindowRow_t row;
        TbSymbolIndexRecord_t record;
        unsigned matched;
        CHECK(tb_symbol_window_row(window, i, &row) &&
            tb_symbol_search_record(search, i, &record, &matched));
        CHECK(tb_symbol_record_equal(&row.identity, &record.identity) &&
            row.source_count == record.source_count);
    }
    tb_symbol_window_destroy(window);
    tb_symbol_search_destroy(search);
    tb_symbol_pattern_destroy(paths);
    tb_symbol_pattern_destroy(names);
    CHECK(budget->used == before);
    return count;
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
    TbSymbolBudget_t construction;
    TbSymbolBudget_t index_account;
    CHECK(tb_symbol_budget_init(&construction, 16 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&index_account, 16 * 1024 * 1024));
    TbSymbolDwarfCatalogRequest_t catalog_request = {
        .provenance = {
            .metadata = {
                .sources             = sources,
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
        },
        .associations      = associations,
        .association_count = count,
        .limits = {
            .scope_nodes        = 64,
            .scope_edges        = 256,
            .relationship_nodes = 64,
            .inline_facts       = 64
        },
        .origin      = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .entry_limit = 100000
    };
    TbSymbolDwarfCatalog_t *catalog = tb_symbol_dwarf_catalog_create(catalog_request,
        (TbSymbolDwarfCatalogBudgets_t) {
            .construction = &construction,
            .index        = &index_account
        });
    CHECK(catalog);
    TbSymbolDwarfCatalogStatus_e status = TB_SYMBOL_DWARF_CATALOG_PENDING;
    for (unsigned turns = 0; status == TB_SYMBOL_DWARF_CATALOG_PENDING; ++turns) {
        CHECK(turns < 5000000);
        status = tb_symbol_dwarf_catalog_step(catalog, 257);
    }
    if (status != TB_SYMBOL_DWARF_CATALOG_READY) {
        TbSymbolDwarfCatalogFailure_t failure = tb_symbol_dwarf_catalog_failure(catalog);
        fprintf(stderr, "%s status=%u stage=%u die=%llu semantic=%u name=%u source=%u\n", path,
            (unsigned)status, (unsigned)failure.stage, (unsigned long long)failure.record.record_offset,
            (unsigned)failure.semantic_status, (unsigned)failure.name_status,
            (unsigned)failure.source_status);
    }
    CHECK(status == TB_SYMBOL_DWARF_CATALOG_READY);
    TbSymbolDwarfCatalogCoverage_t facts;
    CHECK(tb_symbol_dwarf_catalog_coverage(catalog, &facts));
    TbSymbolIndex_t *index = tb_symbol_dwarf_catalog_take_index(catalog);
    CHECK(index && !tb_symbol_dwarf_catalog_take_index(catalog));
    CHECK(facts.definitions + facts.declarations == tb_symbol_index_count(index));
    CHECK(facts.functions + facts.nonlocal_data == tb_symbol_index_count(index));
    CHECK(facts.candidates == facts.definitions + facts.declarations + facts.local_data +
        facts.unsupported_records);
    size_t duplicates = 0;
    size_t methods = 0;
    for (size_t i = 0; i < tb_symbol_index_count(index); ++i) {
        TbSymbolIndexRecord_t record;
        CHECK(tb_symbol_index_record(index, i, &record));
        CHECK(record.identity.kind == TB_SYMBOL_RECORD_DIE && record.identity.content_id == 2);
        CHECK(!equal(record.fields[TB_SYMBOL_INDEX_NAME], "adjusted") &&
            !equal(record.fields[TB_SYMBOL_INDEX_NAME], "device") &&
            !equal(record.fields[TB_SYMBOL_INDEX_NAME], "result"));
        if (record.role == TB_SYMBOL_ROLE_DEFINITION &&
            equal(record.fields[TB_SYMBOL_INDEX_NAME], "duplicate_counter"))
            ++duplicates;
        if (record.kind == TB_SYMBOL_ENTITY_FUNCTION && equal(record.fields[TB_SYMBOL_INDEX_NAME], "method"))
            ++methods;
        for (size_t j = 0; j < record.source_count; ++j) {
            CHECK(record.sources[j].owner.kind == TB_SYMBOL_RECORD_DIE &&
                record.sources[j].owner.content_id == 2);
            CHECK(record.sources[j].path.available && record.sources[j].path.text.bytes);
        }
    }
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_catalog_discard(catalog))
        CHECK(++cleanup < 100000);
    CHECK(construction.used == 0);
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 200000);
    CHECK(budget.used == baseline);
    tb_symbol_sections_destroy(directory);
    CHECK(budget.used == 0 && close(descriptor) == 0 && unlink(temporary) == 0);

    CHECK(methods && query(index, "main", NULL, &construction) == 1);
    if (strstr(path, "type-units") == NULL) {
        CHECK(duplicates == 2 && facts.local_data);
        CHECK(query(index, "duplicate_counter", NULL, &construction) == 2);
        CHECK(query(index, "duplicate_counter", "left/definition.cpp", &construction) == 1);
        CHECK(query(index, "duplicate_counter", "right/definition.cpp", &construction) == 1);
        CHECK(query(index, "overload", NULL, &construction) == 2);
    }
    printf("%s: definitions=%zu declarations=%zu functions=%zu data=%zu locals=%zu "
        "inline=%zu source_derivations=%zu\n", path, facts.definitions, facts.declarations,
        facts.functions, facts.nonlocal_data, facts.local_data, facts.inline_instances,
        facts.source_derivations);
    tb_symbol_index_destroy(index);
    CHECK(construction.used == 0 && index_account.used == 0);
}


int main(int argc, char **argv)
{
    CHECK(argc == 4 && elf_version(EV_CURRENT) != EV_NONE);
    for (int i = 1; i < argc; ++i)
        check_fixture(argv[i]);
    return 0;
}
