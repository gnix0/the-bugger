#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_catalog.h"
#include "symbol/window.h"
#include "../support/check.h"

#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef enum {
    SOURCE_NORMAL,
    SOURCE_NO_FILE,
    SOURCE_ZERO_FILE,
    SOURCE_NO_LINE,
    SOURCE_DUPLICATE_FILE,
    SOURCE_BAD_FILE,
    SOURCE_LONG_PATH,
    SOURCE_RELATIVE,
    SOURCE_NO_DIRECTORY,
    SOURCE_MALFORMED_LINE,
    SOURCE_INTERIOR_LINE,
    SOURCE_BAD_PATH,
    SOURCE_CONTEXT_CONFLICT,
    SOURCE_CROSS_UNIT,
    SOURCE_MIXED_UNIT,
    SOURCE_MULTIPLE_OWNERS,
    SOURCE_IMPLICIT,
    SOURCE_EMPTY_PROGRAM,
    SOURCE_MANY_ROWS,
    SOURCE_DYNAMIC_FILE,
    SOURCE_UNSUPPORTED_LINE,
    SOURCE_EMPTY_PATH
} SourceFixture_e;

static unsigned char image[196608];
static unsigned width;
static unsigned version;
static bool little;
static bool dwarf64;
static size_t at;
static uint64_t selected_offset;
static unsigned line_version;
static uint64_t owner_unit;
static uint64_t owner_record;
static size_t selected_tag;
static long fail_after = -1;
static bool blocked;
static bool read_error;
static size_t inspected;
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
    inspected += bytes;
    if (blocked || read_error) {
        errno = blocked ? EINTR : EIO;
        return -1;
    }
    return __real_pread(fd, buffer, bytes, offset);
}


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


static void text(const char *value)
{
    size_t bytes = strlen(value) + 1;
    CHECK(at + bytes <= sizeof(image));
    memcpy(image + at, value, bytes);
    at += bytes;
}


static size_t begin_unit(void)
{
    size_t start = at;
    if (dwarf64) {
        put(at, 4, UINT32_MAX);
        at += 4;
    }
    at += dwarf64 ? 8 : 4;
    put(at, 2, version);
    at += 2;
    if (version == 5) {
        byte(1);
        byte(width);
    }
    put(at, dwarf64 ? 8 : 4, 0);
    at += dwarf64 ? 8 : 4;
    if (version == 4)
        byte(width);
    return start;
}


static void end_unit(size_t start)
{
    byte(0);
    put(start + (dwarf64 ? 4 : 0), dwarf64 ? 8 : 4, at - start - (dwarf64 ? 12 : 4));
}


static void fixture(SourceFixture_e variant)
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
    put(width == 4 ? 48 : 60, 2, 4);
    bool cross = variant == SOURCE_CROSS_UNIT || variant == SOURCE_MIXED_UNIT ||
        variant == SOURCE_MULTIPLE_OWNERS;
    unsigned offset_width = dwarf64 ? 8 : 4;

    at = 1024;
    size_t start = begin_unit();
    byte(1);
    put(at, offset_width, variant == SOURCE_INTERIOR_LINE ? 1 : 0);
    at += offset_width;
    if (variant != SOURCE_NO_DIRECTORY)
        text(variant == SOURCE_RELATIVE ? "relative" : "/compile");
    selected_offset = at - start;
    byte(2);
    text("f");
    size_t reference = 0;
    size_t other_reference = 0;
    if (cross) {
        reference = at;
        at += offset_width;
        if (variant == SOURCE_MULTIPLE_OWNERS) {
            other_reference = at;
            at += offset_width;
        }
        if (variant == SOURCE_MIXED_UNIT)
            byte(99);
    } else {
        if (variant != SOURCE_NO_FILE && variant != SOURCE_IMPLICIT) {
            byte(variant == SOURCE_ZERO_FILE ? 0 : variant == SOURCE_DYNAMIC_FILE ? 2 : 1);
            if (variant == SOURCE_DUPLICATE_FILE)
                byte(1);
        }
        if (variant != SOURCE_NO_LINE)
            byte(42);
        byte(7);
    }
    owner_unit = 0;
    owner_record = selected_offset;
    end_unit(start);
    if (cross) {
        start = begin_unit();
        owner_unit = start - 1024;
        byte(1);
        put(at, offset_width, 0);
        at += offset_width;
        text("/other");
        owner_record = at - 1024;
        put(reference, offset_width, owner_record);
        byte(3);
        byte(1);
        byte(42);
        byte(7);
        if (variant == SOURCE_MULTIPLE_OWNERS) {
            put(other_reference, offset_width, at - 1024);
            byte(3);
            byte(1);
            byte(43);
            byte(8);
        }
        end_unit(start);
    }
    section(1, 1024, at - 1024);

    at = 131072;
    schema(1, 0x11, true);
    attribute(0x10, TB_SYMBOL_FORM_SEC_OFFSET);
    if (variant != SOURCE_NO_DIRECTORY)
        attribute(0x1b, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    selected_tag = at + 1;
    schema(2, 0x2e, false);
    attribute(3, TB_SYMBOL_FORM_STRING);
    if (cross) {
        attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
        if (variant == SOURCE_MULTIPLE_OWNERS)
            attribute(0x31, TB_SYMBOL_FORM_REF_ADDR);
        if (variant == SOURCE_MIXED_UNIT)
            attribute(0x3b, TB_SYMBOL_FORM_DATA1);
    } else {
        if (variant != SOURCE_NO_FILE) {
            attribute(0x3a, variant == SOURCE_BAD_FILE ? TB_SYMBOL_FORM_FLAG :
                variant == SOURCE_IMPLICIT ? TB_SYMBOL_FORM_IMPLICIT_CONST : TB_SYMBOL_FORM_DATA1);
            if (variant == SOURCE_IMPLICIT)
                byte(1);
            if (variant == SOURCE_DUPLICATE_FILE)
                attribute(0x3a, TB_SYMBOL_FORM_DATA1);
        }
        if (variant != SOURCE_NO_LINE)
            attribute(0x3b, TB_SYMBOL_FORM_DATA1);
        attribute(0x39, TB_SYMBOL_FORM_DATA1);
    }
    attribute(0, 0);
    schema(3, 0x2e, false);
    attribute(0x3a, TB_SYMBOL_FORM_DATA1);
    attribute(0x3b, TB_SYMBOL_FORM_DATA1);
    attribute(0x39, TB_SYMBOL_FORM_DATA1);
    attribute(0, 0);
    byte(0);
    section(2, 131072, at - 131072);

    at = 4096;
    start = at;
    if (dwarf64) {
        put(at, 4, UINT32_MAX);
        at += 4;
    }
    at += offset_width;
    put(at, 2, line_version);
    at += 2;
    if (line_version == 5) {
        byte(width);
        byte(0);
    }
    size_t prologue_length = at;
    at += offset_width;
    size_t prologue_start = at;
    byte(1);
    if (line_version >= 4)
        byte(1);
    byte(1);
    byte(251);
    byte(14);
    byte(13);
    const unsigned counts[] = {0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1};
    for (unsigned i = 0; i < 12; ++i)
        byte(counts[i]);
    if (line_version == 5) {
        byte(1);
        byte(1);
        byte(TB_SYMBOL_FORM_STRING);
        byte(1);
        text(variant == SOURCE_CONTEXT_CONFLICT ? "/different" : cross ? "/other" :
            variant == SOURCE_RELATIVE ? "relative" : "/compile");
        byte(2);
        byte(1);
        byte(TB_SYMBOL_FORM_STRING);
        byte(2);
        byte(TB_SYMBOL_FORM_UDATA);
        byte(2);
        text("zero.c");
        byte(0);
    } else {
        byte(0);
    }
    if (variant == SOURCE_LONG_PATH) {
        memset(image + at, 'x', 70000);
        at += 70000;
        byte(0);
    } else {
        text(variant == SOURCE_EMPTY_PATH ? "" : variant == SOURCE_BAD_PATH ? "bad\n.c" : "file.c");
    }
    byte(0);
    if (line_version < 5) {
        byte(0);
        byte(0);
        byte(0);
    }
    put(prologue_length, offset_width, at - prologue_start);
    if (variant != SOURCE_EMPTY_PROGRAM) {
        byte(0);
        byte(width + 1);
        byte(2);
        put(at, width, 0x1000);
        at += width;
        byte(1);
        if (variant == SOURCE_MANY_ROWS) {
            for (unsigned i = 0; i < 20; ++i)
                byte(1);
        }
        if (variant == SOURCE_DYNAMIC_FILE) {
            byte(0);
            byte(14);
            byte(3);
            text("dynamic.c");
            byte(0);
            byte(0);
            byte(0);
        }
        byte(0);
        byte(variant == SOURCE_MALFORMED_LINE ? 2 : 1);
        byte(variant == SOURCE_UNSUPPORTED_LINE ? 0xff : 1);
    }
    put(start + (dwarf64 ? 4 : 0), offset_width, at - start - (dwarf64 ? 12 : 4));
    section(3, 4096, at - 4096);
}


static void extra_records(unsigned mode)
{
    if (!mode || mode == 4)
        return;
    if (mode == 5) {
        image[1024 + (dwarf64 ? 12 : 4) + 2] = 0xff;
        return;
    }
    if (mode == 3) {
        image[selected_tag] = 0x13;
        return;
    }
    unsigned offset_width = dwarf64 ? 8 : 4;
    size_t length_offset = 1024 + (dwarf64 ? 4 : 0);
    uint64_t length = 0;
    for (unsigned i = 0; i < offset_width; ++i) {
        unsigned j = little ? i : offset_width - 1 - i;
        length |= (uint64_t)image[length_offset + j] << (8 * i);
    }
    at = 1024 + (dwarf64 ? 12 : 4) + (size_t)length - 1;
    if (mode == 2) {
        byte(2);
        text("later");
        byte(32);
        byte(42);
        byte(7);
    } else {
        byte(4);
        text("container");
        byte(5);
        text("local_data");
        byte(0);
        byte(5);
        text("global_data");
        byte(6);
        text("declared_data");
        byte(7);
        byte(8);
        text("OnlyType");
        byte(9);
        byte(5);
        text("unknown_data");
        byte(0);
    }
    byte(0);
    put(length_offset, offset_width, at - 1024 - (dwarf64 ? 12 : 4));
    section(1, 1024, at - 1024);
    if (mode == 2)
        return;

    size_t header = 128 + 2 * (width == 4 ? 40U : 64U);
    size_t field = header + (width == 4 ? 20 : 32);
    uint64_t bytes = 0;
    for (unsigned i = 0; i < width; ++i) {
        unsigned j = little ? i : width - 1 - i;
        bytes |= (uint64_t)image[field + j] << (8 * i);
    }
    at = 131072 + (size_t)bytes - 1;
    schema(4, 0x2e, true);
    attribute(3, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    schema(5, 0x34, false);
    attribute(3, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    schema(6, 0x34, false);
    attribute(3, TB_SYMBOL_FORM_STRING);
    attribute(0x3c, TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(0, 0);
    schema(7, 0x1d, false);
    attribute(0, 0);
    schema(8, 0x13, false);
    attribute(3, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    schema(9, 0x3d, true);
    attribute(0, 0);
    byte(0);
    section(2, 131072, at - 131072);
}


static TbSymbolDwarfCatalogStatus_e drive(TbSymbolDwarfCatalog_t *catalog, unsigned *turns)
{
    *turns = 0;
    TbSymbolDwarfCatalogStatus_e status = TB_SYMBOL_DWARF_CATALOG_PENDING;
    while (status == TB_SYMBOL_DWARF_CATALOG_PENDING) {
        CHECK(++*turns < 2000000);
        TbSymbolDwarfCatalogCoverage_t coverage;
        CHECK(!tb_symbol_dwarf_catalog_coverage(catalog, &coverage) &&
            !tb_symbol_dwarf_catalog_take_index(catalog));
        inspected = 0;
        status = tb_symbol_dwarf_catalog_step(catalog, *turns % 2 ? 257 : 64);
        CHECK(inspected <= 257);
    }
    return status;
}


static void retire(TbSymbolDwarfCatalog_t *catalog, TbSymbolBudget_t *construction, TbSymbolBudget_t *index)
{
    unsigned calls = 0;
    while (!tb_symbol_dwarf_catalog_discard(catalog)) {
        CHECK(++calls < 100000);
        CHECK(!tb_symbol_dwarf_catalog_take_index(catalog));
    }
    CHECK(construction->used == 0 && index->used == 0);
}


static void faults(TbSymbolDwarfCatalogRequest_t request)
{
    TbSymbolBudget_t parent;
    TbSymbolBudget_t construction;
    TbSymbolBudget_t index;
    CHECK(tb_symbol_budget_init(&parent, 64 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&construction, parent.limit, &parent));
    CHECK(tb_symbol_budget_init_child(&index, parent.limit, &parent));
    TbSymbolDwarfCatalogBudgets_t budgets = {
        .construction = &construction,
        .index        = &index
    };
    measured = &parent;
    peak = 0;
    TbSymbolDwarfCatalog_t *catalog = tb_symbol_dwarf_catalog_create(request, budgets);
    CHECK(catalog);
    unsigned turns;
    CHECK(drive(catalog, &turns) == TB_SYMBOL_DWARF_CATALOG_READY);
    size_t required = peak;
    measured = NULL;
    retire(catalog, &construction, &index);
    for (size_t limit = required - 1; limit <= required; ++limit) {
        CHECK(tb_symbol_budget_init(&parent, limit));
        catalog = tb_symbol_dwarf_catalog_create(request, budgets);
        CHECK(catalog);
        CHECK(drive(catalog, &turns) == (limit == required ? TB_SYMBOL_DWARF_CATALOG_READY :
            TB_SYMBOL_DWARF_CATALOG_RESOURCE));
        retire(catalog, &construction, &index);
        CHECK(parent.used == 0);
    }
    CHECK(tb_symbol_budget_init(&parent, 64 * 1024 * 1024));
    bool success = false;
    for (long cut = 0; cut < 1000 && !success; ++cut) {
        fail_after = cut;
        catalog = tb_symbol_dwarf_catalog_create(request, budgets);
        if (catalog) {
            TbSymbolDwarfCatalogStatus_e status = drive(catalog, &turns);
            success = status == TB_SYMBOL_DWARF_CATALOG_READY;
            CHECK(success || status == TB_SYMBOL_DWARF_CATALOG_RESOURCE);
            retire(catalog, &construction, &index);
        }
        fail_after = -1;
        CHECK(parent.used == 0);
    }
    CHECK(success);
    unsigned cancellation_points = turns;
    for (unsigned cut = 0; cut < cancellation_points; ++cut) {
        catalog = tb_symbol_dwarf_catalog_create(request, budgets);
        CHECK(catalog);
        for (unsigned i = 0; i < cut; ++i)
            CHECK(tb_symbol_dwarf_catalog_step(catalog, i % 2 ? 64 : 257) ==
                TB_SYMBOL_DWARF_CATALOG_PENDING);
        CHECK(tb_symbol_dwarf_catalog_cancel(catalog));
        CHECK(tb_symbol_dwarf_catalog_step(catalog, 257) == TB_SYMBOL_DWARF_CATALOG_CANCELLED);
        retire(catalog, &construction, &index);
    }
    catalog = tb_symbol_dwarf_catalog_create(request, budgets);
    CHECK(catalog);
    blocked = true;
    uint64_t before = UINT64_MAX;
    bool stalled = false;
    for (unsigned i = 0; i < 10000; ++i) {
        CHECK(tb_symbol_dwarf_catalog_step(catalog, 257) == TB_SYMBOL_DWARF_CATALOG_PENDING);
        uint64_t progress = tb_symbol_dwarf_catalog_progress(catalog);
        if (progress == before) {
            stalled = true;
            break;
        }
        before = progress;
    }
    CHECK(stalled);
    for (unsigned i = 0; i < 10; ++i) {
        CHECK(tb_symbol_dwarf_catalog_step(catalog, 257) == TB_SYMBOL_DWARF_CATALOG_PENDING);
        CHECK(tb_symbol_dwarf_catalog_progress(catalog) == before);
    }
    blocked = false;
    CHECK(drive(catalog, &turns) == TB_SYMBOL_DWARF_CATALOG_READY);
    retire(catalog, &construction, &index);
    catalog = tb_symbol_dwarf_catalog_create(request, budgets);
    CHECK(catalog);
    read_error = true;
    CHECK(drive(catalog, &turns) == TB_SYMBOL_DWARF_CATALOG_OPERATIONAL);
    read_error = false;
    retire(catalog, &construction, &index);
    CHECK(tb_symbol_budget_init(&index, 1));
    catalog = tb_symbol_dwarf_catalog_create(request, budgets);
    CHECK(catalog && drive(catalog, &turns) == TB_SYMBOL_DWARF_CATALOG_RESOURCE);
    retire(catalog, &construction, &index);
    CHECK(tb_symbol_budget_init_child(&index, parent.limit, &parent));
    uint64_t progress;
    catalog = tb_symbol_dwarf_catalog_create(request, budgets);
    CHECK(catalog);
    progress = tb_symbol_dwarf_catalog_progress(catalog);
    CHECK(tb_symbol_dwarf_catalog_step(catalog, 0) == TB_SYMBOL_DWARF_CATALOG_INVALID);
    CHECK(tb_symbol_dwarf_catalog_step(catalog, 65537) == TB_SYMBOL_DWARF_CATALOG_INVALID);
    CHECK(tb_symbol_dwarf_catalog_progress(catalog) == progress);
    CHECK(tb_symbol_dwarf_catalog_cancel(catalog));
    retire(catalog, &construction, &index);
    request.entry_limit = 0;
    CHECK(!tb_symbol_dwarf_catalog_create(request, budgets) && parent.used == 0);
    printf("catalog faults: peak=%zu cancellation_points=%u\n", required, cancellation_points);
}


static size_t role_query(TbSymbolIndex_t *index, unsigned roles, unsigned origins, TbSymbolBudget_t *budget)
{
    size_t before = budget->used;
    TbSymbolPattern_t *pattern = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .mode = TB_SYMBOL_MATCH_EXACT
    }, budget);
    CHECK(pattern);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_pattern_step(pattern, 17);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolSearchRequest_t request;
    tb_symbol_search_defaults(&request);
    request.name = pattern;
    request.roles = roles;
    request.origins = origins;
    TbSymbolSearch_t *search = tb_symbol_search_create(index, request, budget);
    CHECK(search);
    outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_search_step(search, 17);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    size_t count = tb_symbol_search_count(search);
    tb_symbol_search_destroy(search);
    tb_symbol_pattern_destroy(pattern);
    CHECK(budget->used == before);
    return count;
}


static void run(SourceFixture_e variant, unsigned mode)
{
    fixture(variant);
    extra_records(mode);
    char temporary[] = "/tmp/tb-dwarf-callable-XXXXXX";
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
    TbSymbolBudget_t construction;
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&construction, 64 * 1024 * 1024));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, descriptor, &budget);
    CHECK(directory);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_sections_step(directory, 64);
    TbSymbolSectionsView_t view;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(directory, &view));
    TbSymbolDwarfSourceSelection_t selection = {
        .section_index  = 1,
        .abbrev_section = mode == 4 ? UINT64_MAX : 2,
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
            .units         = 2,
            .abbreviations = 2,
            .dies          = 30,
            .attributes    = 40
        }
    };
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(source_request, &budget);
    CHECK(sources);
    outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_dwarf_sources_step(sources, 257);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolBudget_t index_account;
    CHECK(tb_symbol_budget_init(&index_account, 64 * 1024 * 1024));
    TbSymbolDwarfInfoAssociation_t association = {
        .source_scope = 0,
        .info_scope   = 0
    };
    TbSymbolDwarfCatalogRequest_t request = {
        .provenance = {
            .metadata = {
                .sources             = sources,
                .directory           = view,
                .string_section      = UINT64_MAX,
                .line_string_section = UINT64_MAX,
                .offset_section      = UINT64_MAX,
                .descriptor          = descriptor,
                .text_bytes          = 256 * 1024
            },
            .line_section = 3,
            .line_entries = 16,
            .line_fields  = 32,
            .line_rows    = 64,
            .line_files   = 8,
            .path_bytes   = 128 * 1024,
            .image_directory = {
                .data  = (const unsigned char *)"/image",
                .bytes = 6
            }
        },
        .associations      = &association,
        .association_count = 1,
        .limits = {
            .scope_nodes        = 16,
            .scope_edges        = 32,
            .relationship_nodes = 16,
            .inline_facts       = 16
        },
        .origin      = mode == 1 ? TB_SYMBOL_COMPANION_ORIGIN_COMPANION : TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .entry_limit = 32
    };
    TbSymbolDwarfCatalog_t *catalog = tb_symbol_dwarf_catalog_create(request,
        (TbSymbolDwarfCatalogBudgets_t) {
        .construction = &construction,
        .index        = &index_account
    });
    CHECK(catalog);
    unsigned turns;
    TbSymbolDwarfCatalogStatus_e status = drive(catalog, &turns);
    TbSymbolDwarfCatalogStatus_e expected = mode == 4 ? TB_SYMBOL_DWARF_CATALOG_DEPENDENCY :
        mode == 2 ? TB_SYMBOL_DWARF_CATALOG_MALFORMED :
        variant == SOURCE_DUPLICATE_FILE ? TB_SYMBOL_DWARF_CATALOG_CONFLICT :
        variant == SOURCE_BAD_FILE || variant == SOURCE_MALFORMED_LINE || variant == SOURCE_INTERIOR_LINE ||
        variant == SOURCE_BAD_PATH || (variant == SOURCE_EMPTY_PATH && line_version < 5) ?
        TB_SYMBOL_DWARF_CATALOG_MALFORMED : TB_SYMBOL_DWARF_CATALOG_READY;
    if (status != expected) {
        TbSymbolDwarfCatalogFailure_t failure = tb_symbol_dwarf_catalog_failure(catalog);
        fprintf(stderr, "variant=%u mode=%u width=%u dwarf=%u line=%u dwarf64=%u status=%u expected=%u "
            "stage=%u semantic=%u names=%u source=%u\n", (unsigned)variant, mode, width, version,
            line_version, dwarf64, (unsigned)status, (unsigned)expected,
            (unsigned)failure.stage,
            (unsigned)failure.semantic_status, (unsigned)failure.name_status,
            (unsigned)failure.source_status);
    }
    CHECK(status == expected);
    if (status == TB_SYMBOL_DWARF_CATALOG_READY) {
        TbSymbolDwarfCatalogCoverage_t coverage;
        CHECK(tb_symbol_dwarf_catalog_coverage(catalog, &coverage));
        TbSymbolIndex_t *index = tb_symbol_dwarf_catalog_take_index(catalog);
        CHECK(index && !tb_symbol_dwarf_catalog_take_index(catalog));
        size_t count = mode == 3 || mode == 5 ? 0 : mode == 1 ? 4 : variant == SOURCE_MULTIPLE_OWNERS ? 3 :
            variant == SOURCE_CROSS_UNIT || variant == SOURCE_MIXED_UNIT ? 2 : 1;
        CHECK(tb_symbol_index_count(index) == count);
        if (mode == 1) {
            CHECK(coverage.local_data == 1 && coverage.nonlocal_data == 2 && coverage.functions == 2);
            CHECK(coverage.unsupported_records == 1 && coverage.inline_instances == 1);
            CHECK(coverage.declarations == 1 && coverage.definitions == 3);
        }
        CHECK(coverage.candidates == coverage.definitions + coverage.declarations + coverage.local_data +
            coverage.unsupported_records);
        bool selected = false;
        for (size_t i = 0; i < count; ++i) {
            TbSymbolIndexRecord_t record;
            CHECK(tb_symbol_index_record(index, i, &record));
            if (record.identity.unit_offset || record.identity.record_offset != selected_offset)
                continue;
            selected = true;
            size_t expected_paths = variant == SOURCE_NO_FILE || variant == SOURCE_ZERO_FILE ||
                variant == SOURCE_UNSUPPORTED_LINE || variant == SOURCE_EMPTY_PATH ? 0 :
                variant == SOURCE_MULTIPLE_OWNERS ? (line_version == 5 ? 4 : 2) : line_version == 5 ? 2 : 1;
            if (variant == SOURCE_NO_DIRECTORY && line_version == 5)
                expected_paths = 1;
            CHECK(record.source_count == expected_paths);
            if (record.source_count) {
                CHECK(record.sources[0].owner.unit_offset == owner_unit &&
                    record.sources[0].owner.record_offset == owner_record);
                if (variant == SOURCE_MULTIPLE_OWNERS || variant == SOURCE_MIXED_UNIT ||
                    (variant == SOURCE_CONTEXT_CONFLICT && line_version == 5)) {
                    CHECK(record.source_ambiguous && !record.has_line);
                }
                if (variant == SOURCE_LONG_PATH)
                    CHECK(record.sources[0].path.text.bytes == 70009);
            }
        }
        CHECK(selected == (mode != 3 && mode != 5));
        if (mode == 5)
            CHECK(coverage.sources.unsupported_units == 1);
        unsigned origin = mode == 1 ? TB_SYMBOL_SEARCH_COMPANION : TB_SYMBOL_SEARCH_PRIMARY;
        CHECK(role_query(index, TB_SYMBOL_SEARCH_DEFINITION, origin, &budget) == coverage.definitions);
        CHECK(role_query(index, TB_SYMBOL_SEARCH_DECLARATION, origin, &budget) == coverage.declarations);
        CHECK(role_query(index, TB_SYMBOL_SEARCH_DEFINITION,
            mode == 1 ? TB_SYMBOL_SEARCH_PRIMARY : TB_SYMBOL_SEARCH_COMPANION, &budget) == 0);
        tb_symbol_index_destroy(index);
    } else {
        CHECK(!tb_symbol_dwarf_catalog_take_index(catalog));
    }
    retire(catalog, &construction, &index_account);
    if (mode == 1 && width == 8 && little && !dwarf64 && version == 5 && line_version == 5) {
        for (size_t limit = 5; limit <= 6; ++limit) {
            request.entry_limit = limit;
            catalog = tb_symbol_dwarf_catalog_create(request, (TbSymbolDwarfCatalogBudgets_t) {
                .construction = &construction,
                .index        = &index_account
            });
            CHECK(catalog);
            CHECK(drive(catalog, &turns) == (limit == 6 ? TB_SYMBOL_DWARF_CATALOG_READY :
                TB_SYMBOL_DWARF_CATALOG_RESOURCE));
            retire(catalog, &construction, &index_account);
        }
    }
    if (variant == SOURCE_NORMAL && !mode && width == 8 && little && !dwarf64 &&
        version == 5 && line_version == 5)
        faults(request);
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 100000);
    tb_symbol_sections_destroy(directory);
    CHECK(budget.used == 0 && close(descriptor) == 0 && unlink(temporary) == 0);
}


int main(void)
{
    size_t cases = 0;
    for (width = 4; width <= 8; width += 4) {
        for (version = 4; version <= 5; ++version) {
            for (line_version = 2; line_version <= 5; ++line_version) {
                for (unsigned endian = 0; endian < 2; ++endian) {
                    little = endian == 0;
                    for (unsigned format = 0; format < 2; ++format) {
                        dwarf64 = format != 0;
                        for (SourceFixture_e variant = SOURCE_NORMAL;
                             variant <= SOURCE_EMPTY_PATH; ++variant) {
                            if ((variant == SOURCE_IMPLICIT && version != 5) ||
                                (variant == SOURCE_DYNAMIC_FILE && line_version == 5))
                                continue;
                            run(variant, 0);
                            ++cases;
                        }
                        run(SOURCE_NORMAL, 1);
                        run(SOURCE_NORMAL, 2);
                        run(SOURCE_NORMAL, 3);
                        run(SOURCE_NORMAL, 4);
                        cases += 4;
                        if (version == 5) {
                            run(SOURCE_NORMAL, 5);
                            ++cases;
                        }
                    }
                }
            }
        }
    }
    printf("DWARF catalog: %zu encoded cases passed\n", cases);
    return 0;
}
