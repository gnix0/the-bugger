#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_parameters.h"
#include "../support/check.h"

#include <elf.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef enum {
    PARAMETER_NORMAL,
    PARAMETER_VARIADIC,
    PARAMETER_EMPTY,
    PARAMETER_UNLINKED,
    PARAMETER_CONFLICT,
    PARAMETER_MISSING,
    PARAMETER_DUPLICATE
} ParameterFixture_e;

static unsigned char image[8192];
static unsigned width;
static unsigned version;
static bool little;
static size_t at;
static uint64_t selected_offset;

static void put(size_t offset, unsigned bytes, uint64_t value)
{
    CHECK(bytes <= 8 && offset + bytes <= sizeof(image));
    for (unsigned i = 0; i < bytes; ++i) {
        unsigned index = little ? i : bytes - 1 - i;
        image[offset + index] = (unsigned char)(value >> (8 * i));
    }
}


static void byte(unsigned value)
{
    CHECK(at < sizeof(image) && value <= UINT8_MAX);
    image[at++] = (unsigned char)value;
}


static void section(unsigned index, size_t offset, size_t bytes)
{
    size_t header = 128 + index * (width == 4 ? 40U : 64U);
    put(header + 4, 4, SHT_PROGBITS);
    put(header + (width == 4 ? 16 : 24), width, offset);
    put(header + (width == 4 ? 20 : 32), width, bytes);
    put(header + (width == 4 ? 32 : 48), width, 1);
}


static void schema(unsigned code, unsigned tag, bool children)
{
    byte(code);
    byte(tag);
    byte(children ? 1 : 0);
}


static void attribute(unsigned name, unsigned form)
{
    byte(name);
    byte(form);
}


static void fixture(ParameterFixture_e variant)
{
    memset(image, 0, sizeof(image));
    memcpy(image, ELFMAG, SELFMAG);
    image[EI_CLASS] = width == 4 ? ELFCLASS32 : ELFCLASS64;
    image[EI_DATA] = little ? ELFDATA2LSB : ELFDATA2MSB;
    image[EI_VERSION] = EV_CURRENT;
    put(16, 2, ET_EXEC);
    put(18, 2, EM_RISCV);
    put(20, 4, EV_CURRENT);
    put(width == 4 ? 32 : 40, width, 128);
    put(width == 4 ? 40 : 52, 2, width == 4 ? 52 : 64);
    put(width == 4 ? 46 : 58, 2, width == 4 ? 40 : 64);
    put(width == 4 ? 48 : 60, 2, 3);

    at = 1024;
    size_t start = at;
    at += 4;
    put(at, 2, version);
    at += 2;
    if (version == 5) {
        byte(1);
        byte(width);
    }
    put(at, 4, 0);
    at += 4;
    if (version == 4)
        byte(width);
    byte(1);
    put(at, 2, 4);
    at += 2;
    selected_offset = at - start;
    byte(2);
    size_t specification = at;
    at += 4;
    size_t references[2] = {0};
    if (variant != PARAMETER_EMPTY) {
        byte(variant == PARAMETER_UNLINKED ? 5 : 3);
        if (variant != PARAMETER_UNLINKED) {
            references[0] = at;
            at += 4;
            if (variant == PARAMETER_DUPLICATE) {
                references[1] = at;
                at += 4;
            }
        }
        if (variant == PARAMETER_CONFLICT) {
            byte(3);
            references[1] = at;
            at += 4;
        }
    }
    byte(0);
    size_t declaration = at - start;
    byte(4);
    size_t parameter = at - start;
    if (variant != PARAMETER_EMPTY)
        byte(5);
    if (variant == PARAMETER_VARIADIC)
        byte(6);
    byte(0);
    byte(0);
    put(start, 4, at - start - 4);
    put(specification, 4, declaration);
    if (references[0])
        put(references[0], 4, variant == PARAMETER_MISSING ? 0xffff : parameter);
    if (references[1])
        put(references[1], 4, parameter);
    section(1, start, at - start);

    at = 4096;
    schema(1, 0x11, true);
    attribute(0x13, TB_SYMBOL_FORM_DATA2);
    attribute(0, 0);
    schema(2, 0x2e, true);
    attribute(0x47, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(3, 0x05, false);
    attribute(0x31, TB_SYMBOL_FORM_REF4);
    if (variant == PARAMETER_DUPLICATE)
        attribute(0x31, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(4, 0x2e, true);
    attribute(0x3c, TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(0, 0);
    schema(5, 0x05, false);
    attribute(0, 0);
    schema(6, 0x18, false);
    attribute(0, 0);
    byte(0);
    section(2, 4096, at - 4096);
}


static void run(ParameterFixture_e variant)
{
    fixture(variant);
    char temporary[] = "/tmp/tb-dwarf-parameters-XXXXXX";
    int writer = mkstemp(temporary);
    CHECK(writer >= 0 && write(writer, image, sizeof(image)) == (ssize_t)sizeof(image));
    CHECK(fchmod(writer, 0400) == 0 && close(writer) == 0);
    int descriptor = open(temporary, O_RDONLY | O_CLOEXEC);
    struct stat info;
    CHECK(descriptor >= 0 && fstat(descriptor, &info) == 0);
    TbSymbolStorageInfo_t backing = {
        .key = {
            .device = (uint64_t)info.st_dev,
            .inode  = (uint64_t)info.st_ino
        },
        .bytes = sizeof(image)
    };
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 16 * 1024 * 1024));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, descriptor, &budget);
    CHECK(directory);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_sections_step(directory, 64);
    TbSymbolSectionsView_t view;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(directory, &view));
    TbSymbolDwarfSourceSelection_t selection = {
        .section_index  = 1,
        .abbrev_section = 2,
        .kind           = TB_SYMBOL_DWARF_INFO
    };
    TbSymbolDwarfSourcesRequest_t source_request = {
        .capture = {
            .context          = 1,
            .revision         = 1,
            .content          = 1,
            .content_revision = 1,
            .slot             = 1,
            .backing          = backing
        },
        .directory  = view,
        .selections = &selection,
        .count      = 1,
        .descriptor = descriptor,
        .limits = {
            .scopes        = 1,
            .units         = 1,
            .abbreviations = 1,
            .dies          = 20,
            .attributes    = 30
        }
    };
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(source_request, &budget);
    CHECK(sources);
    outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_dwarf_sources_step(sources, 64);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolDwarfSemanticsRequest_t semantic_request = {
        .sources = sources,
        .selected = {
            .backing       = backing,
            .section_index = 1,
            .unit_offset   = 0,
            .record_offset = selected_offset,
            .entry_index   = UINT64_MAX
        },
        .limits = {
            .scope_nodes        = 16,
            .scope_edges        = 32,
            .relationship_nodes = 16,
            .inline_facts       = 16
        }
    };
    TbSymbolDwarfSemantics_t *semantics = tb_symbol_dwarf_semantics_create(semantic_request, &budget);
    CHECK(semantics);
    TbSymbolDwarfSemanticStatus_e semantic_status = TB_SYMBOL_SEMANTIC_PENDING;
    while (semantic_status == TB_SYMBOL_SEMANTIC_PENDING)
        semantic_status = tb_symbol_dwarf_semantics_step(semantics, 1);
    CHECK(semantic_status == TB_SYMBOL_SEMANTIC_READY);
    size_t before = budget.used;
    TbSymbolDwarfParametersRequest_t request = {
        .sources              = sources,
        .semantics            = semantics,
        .limits               = semantic_request.limits,
        .parameters           = 32,
        .relationship_records = 64
    };
    TbSymbolDwarfParameters_t *parameters = tb_symbol_dwarf_parameters_create(request, &budget);
    CHECK(parameters);
    TbSymbolDwarfParametersStatus_e status = TB_SYMBOL_DWARF_PARAMETERS_PENDING;
    unsigned turns = 0;
    TbSymbolDwarfParametersView_t result;
    while (status == TB_SYMBOL_DWARF_PARAMETERS_PENDING) {
        CHECK(++turns < 100000 && !tb_symbol_dwarf_parameters_view(parameters, &result));
        status = tb_symbol_dwarf_parameters_step(parameters, 1);
    }
    if (variant == PARAMETER_CONFLICT || variant == PARAMETER_DUPLICATE) {
        CHECK(status == TB_SYMBOL_DWARF_PARAMETERS_CONFLICT);
        CHECK(!tb_symbol_dwarf_parameters_view(parameters, &result));
        CHECK(tb_symbol_dwarf_parameters_failure(parameters).stage ==
            (variant == PARAMETER_CONFLICT ? TB_SYMBOL_DWARF_PARAMETERS_CORRESPONDENCE :
                TB_SYMBOL_DWARF_PARAMETERS_INVENTORY));
    } else if (variant == PARAMETER_MISSING) {
        CHECK(status == TB_SYMBOL_DWARF_PARAMETERS_DEPENDENCY);
        CHECK(!tb_symbol_dwarf_parameters_view(parameters, &result));
    } else {
        CHECK(status == (variant == PARAMETER_UNLINKED ? TB_SYMBOL_DWARF_PARAMETERS_PARTIAL :
            TB_SYMBOL_DWARF_PARAMETERS_READY));
        CHECK(tb_symbol_dwarf_parameters_view(parameters, &result));
        CHECK(result.source.correspondence.callables.count == 2 && result.source.selected_scope == 1);
        CHECK(result.source.correspondence.link_count ==
            (variant == PARAMETER_EMPTY || variant == PARAMETER_UNLINKED ? 0 : 1));
        CHECK(result.source.correspondence.scopes[1].count ==
            (variant == PARAMETER_EMPTY ? 0 : variant == PARAMETER_VARIADIC ? 2 : 1));
        CHECK(result.source.slots[1].variadic == (variant == PARAMETER_VARIADIC));
        if (variant == PARAMETER_UNLINKED)
            CHECK(result.source.reasons & TB_SYMBOL_PARAMETER_SOURCE_UNLINKED);
    }
    while (!tb_symbol_dwarf_parameters_discard(parameters))
        CHECK(++turns < 200000);
    CHECK(budget.used == before);
    while (!tb_symbol_dwarf_semantics_discard(semantics))
        CHECK(++turns < 300000);
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++turns < 400000);
    tb_symbol_sections_destroy(directory);
    CHECK(budget.used == 0 && close(descriptor) == 0 && unlink(temporary) == 0);
}


int main(void)
{
    for (width = 4; width <= 8; width += 4) {
        for (version = 4; version <= 5; ++version) {
            for (unsigned endian = 0; endian < 2; ++endian) {
                little = endian == 0;
                for (ParameterFixture_e variant = PARAMETER_NORMAL; variant <= PARAMETER_DUPLICATE; ++variant)
                    run(variant);
            }
        }
    }
    return 0;
}
