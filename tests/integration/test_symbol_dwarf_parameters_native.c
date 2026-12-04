#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_parameters.h"
#include "../support/check.h"

#include <fcntl.h>
#include <gelf.h>
#include <libelf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static long fail_after = -1;
static bool forbid_reads;
static TbSymbolBudget_t *measured;
static size_t peak;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
ssize_t __real_pread(int fd, void *buffer, size_t bytes, off_t offset);
void *__wrap_malloc(size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);
ssize_t __wrap_pread(int fd, void *buffer, size_t bytes, off_t offset);

void *__wrap_malloc(size_t bytes)
{
    if (measured && measured->used > peak)
        peak = measured->used;
    return fail_after >= 0 && fail_after-- == 0 ? NULL : __real_malloc(bytes);
}


void *__wrap_calloc(size_t count, size_t bytes)
{
    if (measured && measured->used > peak)
        peak = measured->used;
    return fail_after >= 0 && fail_after-- == 0 ? NULL : __real_calloc(count, bytes);
}


ssize_t __wrap_pread(int fd, void *buffer, size_t bytes, off_t offset)
{
    CHECK(!forbid_reads);
    return __real_pread(fd, buffer, bytes, offset);
}


static void retire(TbSymbolDwarfParameters_t *parameters, TbSymbolBudget_t *budget)
{
    unsigned count = 0;
    while (!tb_symbol_dwarf_parameters_discard(parameters))
        CHECK(++count < 100000);
    CHECK(budget->used == 0);
}


static TbSymbolDwarfParametersStatus_e drive(TbSymbolDwarfParameters_t *parameters, unsigned *turns)
{
    TbSymbolDwarfParametersStatus_e status = TB_SYMBOL_DWARF_PARAMETERS_PENDING;
    *turns = 0;
    while (status == TB_SYMBOL_DWARF_PARAMETERS_PENDING) {
        CHECK(++*turns < 1000000);
        status = tb_symbol_dwarf_parameters_step(parameters, 1);
    }
    return status;
}


static void fault_checks(TbSymbolDwarfParametersRequest_t request)
{
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    measured = &budget;
    peak = 0;
    TbSymbolDwarfParameters_t *parameters = tb_symbol_dwarf_parameters_create(request, &budget);
    CHECK(parameters);
    unsigned turns;
    TbSymbolDwarfParametersStatus_e expected = drive(parameters, &turns);
    CHECK(expected == TB_SYMBOL_DWARF_PARAMETERS_READY || expected == TB_SYMBOL_DWARF_PARAMETERS_PARTIAL);
    size_t required = peak;
    measured = NULL;
    retire(parameters, &budget);

    for (size_t limit = required - 1; limit <= required; ++limit) {
        CHECK(tb_symbol_budget_init(&budget, limit));
        parameters = tb_symbol_dwarf_parameters_create(request, &budget);
        CHECK(parameters);
        unsigned steps;
        TbSymbolDwarfParametersStatus_e status = drive(parameters, &steps);
        CHECK(status == (limit == required ? expected : TB_SYMBOL_DWARF_PARAMETERS_RESOURCE));
        TbSymbolDwarfParametersView_t view;
        CHECK(tb_symbol_dwarf_parameters_view(parameters, &view) == (limit == required));
        retire(parameters, &budget);
    }
    TbSymbolBudget_t parent;
    CHECK(tb_symbol_budget_init(&parent, required - 1));
    CHECK(tb_symbol_budget_init_child(&budget, required, &parent));
    parameters = tb_symbol_dwarf_parameters_create(request, &budget);
    CHECK(parameters);
    unsigned steps;
    CHECK(drive(parameters, &steps) == TB_SYMBOL_DWARF_PARAMETERS_RESOURCE);
    retire(parameters, &budget);
    CHECK(parent.used == 0);

    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    bool success = false;
    for (long allocation = 0; allocation < 1000 && !success; ++allocation) {
        fail_after = allocation;
        parameters = tb_symbol_dwarf_parameters_create(request, &budget);
        if (parameters) {
            TbSymbolDwarfParametersStatus_e status = drive(parameters, &steps);
            success = status == expected;
            CHECK(success || status == TB_SYMBOL_DWARF_PARAMETERS_RESOURCE);
            TbSymbolDwarfParametersView_t view;
            CHECK(tb_symbol_dwarf_parameters_view(parameters, &view) == success);
            retire(parameters, &budget);
        }
        CHECK(budget.used == 0);
        fail_after = -1;
    }
    CHECK(success);
    for (unsigned cancel = 0; cancel < turns; ++cancel) {
        parameters = tb_symbol_dwarf_parameters_create(request, &budget);
        CHECK(parameters);
        for (unsigned step = 0; step < cancel; ++step)
            CHECK(tb_symbol_dwarf_parameters_step(parameters, 1) == TB_SYMBOL_DWARF_PARAMETERS_PENDING);
        uint64_t progress = tb_symbol_dwarf_parameters_progress(parameters);
        CHECK(tb_symbol_dwarf_parameters_step(parameters, 0) == TB_SYMBOL_DWARF_PARAMETERS_INVALID);
        CHECK(tb_symbol_dwarf_parameters_step(parameters, 257) == TB_SYMBOL_DWARF_PARAMETERS_INVALID);
        CHECK(tb_symbol_dwarf_parameters_progress(parameters) == progress);
        CHECK(tb_symbol_dwarf_parameters_cancel(parameters));
        CHECK(tb_symbol_dwarf_parameters_step(parameters, 1) == TB_SYMBOL_DWARF_PARAMETERS_CANCELLED);
        TbSymbolDwarfParametersView_t view;
        CHECK(!tb_symbol_dwarf_parameters_view(parameters, &view));
        retire(parameters, &budget);
    }
    TbSymbolDwarfParametersRequest_t limited = request;
    limited.parameters = 1;
    parameters = tb_symbol_dwarf_parameters_create(limited, &budget);
    CHECK(parameters && drive(parameters, &steps) == TB_SYMBOL_DWARF_PARAMETERS_RESOURCE);
    retire(parameters, &budget);
    limited = request;
    limited.relationship_records = 1;
    parameters = tb_symbol_dwarf_parameters_create(limited, &budget);
    CHECK(parameters && drive(parameters, &steps) == TB_SYMBOL_DWARF_PARAMETERS_RESOURCE);
    retire(parameters, &budget);
    limited = request;
    limited.parameters = 0;
    CHECK(!tb_symbol_dwarf_parameters_create(limited, &budget) && budget.used == 0);
    printf("fault checks: %u cancellation points, exact peak %zu bytes\n", turns, required);
}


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
    bool fault_tested = false;
    size_t functions = 0;
    size_t partial = 0;
    size_t links = 0;
    size_t parameters_seen = 0;
    (void)types;
    (void)strings;
    (void)line_strings;
    (void)offsets;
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
            TbSymbolDwarfSemanticStatus_e status = TB_SYMBOL_SEMANTIC_PENDING;
            for (unsigned turn = 0; turn < 100000 && status == TB_SYMBOL_SEMANTIC_PENDING; ++turn)
                status = tb_symbol_dwarf_semantics_step(semantics, 17);
            CHECK(status == TB_SYMBOL_SEMANTIC_READY);
            size_t semantic_charge = budget.used;
            TbSymbolDwarfParametersRequest_t parameter_request = {
                .sources           = sources,
                .semantics         = semantics,
                .associations      = associations,
                .association_count = count,
                .limits            = semantic_request.limits,
                .parameters        = 1024,
                .relationship_records = 4096
            };
            forbid_reads = true;
            TbSymbolDwarfParameters_t *parameters =
                tb_symbol_dwarf_parameters_create(parameter_request, &budget);
            CHECK(parameters);
            TbSymbolDwarfParametersView_t value;
            CHECK(!tb_symbol_dwarf_parameters_view(parameters, &value));
            TbSymbolDwarfParametersStatus_e result = TB_SYMBOL_DWARF_PARAMETERS_PENDING;
            for (unsigned turn = 0; turn < 1000000 && result == TB_SYMBOL_DWARF_PARAMETERS_PENDING; ++turn)
                result = tb_symbol_dwarf_parameters_step(parameters, 17);
            if (result != TB_SYMBOL_DWARF_PARAMETERS_READY && result != TB_SYMBOL_DWARF_PARAMETERS_PARTIAL) {
                TbSymbolDwarfParametersFailure_t failure = tb_symbol_dwarf_parameters_failure(parameters);
                fprintf(stderr, "%s unit=%zu die=%llu result=%u stage=%u scope=%zu parameter=%zu "
                    "graph=%u relation=%u\n", path, i, (unsigned long long)die, (unsigned)result,
                    (unsigned)failure.stage, failure.scope, failure.parameter,
                    (unsigned)failure.relationships.graph_status,
                    (unsigned)failure.relationships.graph.relation_status);
            }
            CHECK((result == TB_SYMBOL_DWARF_PARAMETERS_READY ||
                   result == TB_SYMBOL_DWARF_PARAMETERS_PARTIAL) &&
                tb_symbol_dwarf_parameters_view(parameters, &value));
            CHECK(value.capture.context == request.capture.context && value.selected.entry_index == die);
            const TbSymbolParameterLinksView_t *correspondence = &value.source.correspondence;
            CHECK(correspondence->callables.count && correspondence->scopes);
            for (size_t scope = 0; scope < correspondence->callables.count; ++scope) {
                const TbSymbolParametersView_t *inventory = &correspondence->scopes[scope];
                TbSymbolDwarfSourceLookup_t lookup;
                CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, inventory->selected) ==
                    TB_SYMBOL_REFERENCE_PENDING);
                TbSymbolReferenceStatus_e found = TB_SYMBOL_REFERENCE_PENDING;
                while (found == TB_SYMBOL_REFERENCE_PENDING)
                    found = tb_symbol_dwarf_source_lookup_step(&lookup, 17);
                TbSymbolDwarfSourceView_t source;
                TbSymbolReferenceTarget_t record;
                CHECK(found == TB_SYMBOL_REFERENCE_FOUND &&
                    tb_symbol_dwarf_source_lookup_view(&lookup, &source, &record));
                size_t seen = 0;
                for (uint64_t child = record.entry_index + 1; child < source.tree.count; ++child) {
                    const TbSymbolDieEntry_t *entry = &source.tree.entries[child];
                    if (entry->parent < record.entry_index)
                        break;
                    if (entry->parent != record.entry_index || (entry->tag != 0x05 && entry->tag != 0x18))
                        continue;
                    CHECK(seen < inventory->count);
                    CHECK(inventory->parameters[seen].record.record_offset == entry->offset);
                    CHECK(inventory->parameters[seen].unspecified == (entry->tag == 0x18));
                    ++seen;
                }
                CHECK(seen == inventory->count);
                parameters_seen += seen;
            }
            if (!fault_tested && correspondence->link_count) {
                fault_checks(parameter_request);
                fault_tested = true;
            }
            links += correspondence->link_count;
            ++functions;
            if (result == TB_SYMBOL_DWARF_PARAMETERS_PARTIAL) {
                CHECK(value.source.reasons);
                ++partial;
            }
            if (value.source.selected_scope != SIZE_MAX)
                CHECK(value.source.selected_scope < correspondence->callables.count);
            unsigned cleanup = 0;
            CHECK(!tb_symbol_dwarf_parameters_discard(parameters));
            CHECK(!tb_symbol_dwarf_parameters_view(parameters, &value));
            while (!tb_symbol_dwarf_parameters_discard(parameters))
                CHECK(++cleanup < 100000);
            CHECK(budget.used == semantic_charge);
            forbid_reads = false;
            while (!tb_symbol_dwarf_semantics_discard(semantics))
                CHECK(++cleanup < 200000);
            CHECK(budget.used == before);
        }
    }
    CHECK(functions && parameters_seen);
    if (!types)
        CHECK(links == 8 && fault_tested);
    printf("%s: callables=%zu partial=%zu parameters=%zu links=%zu\n",
        path, functions, partial, parameters_seen, links);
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
