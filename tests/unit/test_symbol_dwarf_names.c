#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_names.h"
#include "../support/check.h"

#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef enum {
    NAME_NORMAL,
    NAME_EMPTY,
    NAME_ANONYMOUS,
    NAME_LANGUAGE,
    NAME_DUPLICATE,
    NAME_CONFLICT,
    NAME_LANGUAGE_DUPLICATE,
    NAME_UNTERMINATED,
    NAME_MISSING_SECTION,
    NAME_NO_LINKAGE,
    NAME_RAW,
    NAME_ALL_EMPTY,
    NAME_LONG
} NameFixture_e;

static unsigned char image[200000];
static unsigned width;
static unsigned version;
static TbSymbolByteOrder_e order;
static size_t at;
static size_t name_bytes;
static size_t linkage_offset;
static size_t linkage_bytes;
static uint64_t selected_offset;
static size_t inspected;
static size_t allowance;
static bool measuring;
static bool blocked;
static unsigned stalls;
static int read_error;
static long fail_after = -1;
static TbSymbolBudget_t *observed;
static size_t peak;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
ssize_t __real_pread(int fd, void *buffer, size_t bytes, off_t offset);
void *__wrap_malloc(size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);
ssize_t __wrap_pread(int fd, void *buffer, size_t bytes, off_t offset);

void *__wrap_malloc(size_t bytes)
{
    if (observed && observed->used > peak)
        peak = observed->used;
    return fail_after >= 0 && fail_after-- == 0 ? NULL : __real_malloc(bytes);
}


void *__wrap_calloc(size_t count, size_t bytes)
{
    if (observed && observed->used > peak)
        peak = observed->used;
    return fail_after >= 0 && fail_after-- == 0 ? NULL : __real_calloc(count, bytes);
}


ssize_t __wrap_pread(int fd, void *buffer, size_t bytes, off_t offset)
{
    if (measuring) {
        inspected += bytes;
        CHECK(inspected <= allowance);
    }
    if (blocked || read_error) {
        errno = blocked ? EINTR : read_error;
        read_error = 0;
        ++stalls;
        return -1;
    }
    return __real_pread(fd, buffer, bytes, offset);
}


static void put(size_t offset, unsigned bytes, uint64_t value)
{
    CHECK(bytes <= 8 && offset + bytes <= sizeof(image));
    for (unsigned i = 0; i < bytes; ++i) {
        unsigned index = order == TB_SYMBOL_LITTLE_ENDIAN ? i : bytes - 1 - i;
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


static size_t unit(NameFixture_e variant)
{
    size_t start = at;
    put(at + 4, 2, version);
    if (version == 4) {
        put(at + 6, 4, 0);
        put(at + 10, 1, width);
        at += 11;
    } else {
        put(at + 6, 1, 1);
        put(at + 7, 1, width);
        put(at + 8, 4, 0);
        at += 12;
    }
    byte(1);
    put(at, 2, variant == NAME_LANGUAGE ? 0x9999 : 0x002a);
    at += 2;
    if (variant == NAME_LANGUAGE_DUPLICATE) {
        put(at, 2, 0x002a);
        at += 2;
    }
    return start;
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


static void fixture(NameFixture_e variant)
{
    memset(image, 0, sizeof(image));
    memcpy(image, ELFMAG, SELFMAG);
    image[EI_CLASS] = width == 4 ? ELFCLASS32 : ELFCLASS64;
    image[EI_DATA] = order == TB_SYMBOL_LITTLE_ENDIAN ? ELFDATA2LSB : ELFDATA2MSB;
    image[EI_VERSION] = EV_CURRENT;
    put(16, 2, ET_EXEC);
    put(18, 2, EM_RISCV);
    put(20, 4, EV_CURRENT);
    put(width == 4 ? 32 : 40, width, 128);
    put(width == 4 ? 40 : 52, 2, width == 4 ? 52 : 64);
    put(width == 4 ? 46 : 58, 2, width == 4 ? 40 : 64);
    put(width == 4 ? 48 : 60, 2, 4);

    name_bytes = variant == NAME_LONG ? 70000 : variant == NAME_EMPTY || variant == NAME_ALL_EMPTY ? 0 : 5;
    if (variant == NAME_LONG) {
        memset(image + 8192, 'n', name_bytes);
    } else if (variant == NAME_RAW) {
        const unsigned char raw[] = {0xff, 'x', ':', ':', 0xc3, 0xa9};
        name_bytes = sizeof(raw);
        memcpy(image + 8192, raw, name_bytes);
    } else if (name_bytes) {
        memcpy(image + 8192, "value", name_bytes);
    }
    linkage_offset = name_bytes + 1;
    const char *linkage = variant == NAME_ALL_EMPTY ? "" : "_ZN5outer5valueEv";
    linkage_bytes = strlen(linkage);
    memcpy(image + 8192 + linkage_offset, linkage, linkage_bytes + 1);
    size_t other = linkage_offset + linkage_bytes + 1;
    memcpy(image + 8192 + other, "other", 6);
    section(3, 8192, variant == NAME_UNTERMINATED ? name_bytes : other + 6);

    at = 1024;
    size_t first = unit(variant);
    selected_offset = at - 1024;
    byte(2);
    size_t reference = at;
    at += 4;
    size_t origin = at;
    if (variant == NAME_CONFLICT)
        at += 4;
    if (variant != NAME_NO_LINKAGE) {
        put(at, 4, linkage_offset);
        at += 4;
    }
    byte(0);
    put(first, 4, at - first - 4);
    size_t second = unit(variant);
    byte(3);
    if (variant != NAME_ANONYMOUS) {
        memcpy(image + at, "outer", 6);
        at += 6;
    }
    size_t declaration = at - 1024;
    byte(4);
    put(at, 4, 0);
    at += 4;
    if (variant == NAME_DUPLICATE) {
        put(at, 4, 0);
        at += 4;
    }
    if (variant == NAME_CONFLICT) {
        put(origin, 4, at - 1024);
        byte(4);
        put(at, 4, other);
        at += 4;
    }
    byte(0);
    byte(0);
    put(second, 4, at - second - 4);
    put(reference, 4, declaration);
    section(1, 1024, at - 1024);

    at = 4096;
    schema(1, 0x11, true);
    attribute(0x13, TB_SYMBOL_FORM_DATA2);
    if (variant == NAME_LANGUAGE_DUPLICATE)
        attribute(0x13, TB_SYMBOL_FORM_DATA2);
    attribute(0, 0);
    schema(2, 0x2e, false);
    attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
    if (variant == NAME_CONFLICT)
        attribute(0x31, TB_SYMBOL_FORM_REF_ADDR);
    if (variant != NAME_NO_LINKAGE)
        attribute(0x6e, TB_SYMBOL_FORM_STRP);
    attribute(0, 0);
    schema(3, 0x39, true);
    if (variant != NAME_ANONYMOUS)
        attribute(3, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    schema(4, 0x2e, false);
    attribute(0x3c, TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(3, TB_SYMBOL_FORM_STRP);
    if (variant == NAME_DUPLICATE)
        attribute(3, TB_SYMBOL_FORM_STRP);
    attribute(0, 0);
    byte(0);
    section(2, 4096, at - 4096);
}


static TbSymbolDwarfNamesStatus_e step(TbSymbolDwarfNames_t *names, size_t bytes)
{
    inspected = 0;
    allowance = bytes;
    measuring = true;
    TbSymbolDwarfNamesStatus_e status = tb_symbol_dwarf_names_step(names, bytes);
    measuring = false;
    return status;
}


static TbSymbolDwarfNamesStatus_e finish(TbSymbolDwarfNames_t *names, size_t bytes)
{
    TbSymbolDwarfNamesStatus_e status = TB_SYMBOL_DWARF_NAMES_PENDING;
    for (unsigned turn = 0; turn < 1000000 && status == TB_SYMBOL_DWARF_NAMES_PENDING; ++turn) {
        TbSymbolDwarfNamesView_t view;
        CHECK(!tb_symbol_dwarf_names_view(names, &view));
        status = step(names, bytes);
    }
    CHECK(status != TB_SYMBOL_DWARF_NAMES_PENDING);
    return status;
}


static void discard(TbSymbolDwarfNames_t *names, TbSymbolBudget_t *budget)
{
    unsigned calls = 0;
    while (!tb_symbol_dwarf_names_discard(names)) {
        CHECK(++calls < 100);
        TbSymbolDwarfNamesView_t view;
        CHECK(!tb_symbol_dwarf_names_view(names, &view));
    }
    CHECK(!budget->used);
}


static void run(NameFixture_e variant)
{
    fixture(variant);
    char temporary[] = "/tmp/tb-dwarf-names-XXXXXX";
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
    TbSymbolBudget_t cache;
    TbSymbolBudget_t context;
    TbSymbolBudget_t aggregate;
    TbSymbolBudget_t construction;
    CHECK(tb_symbol_budget_init(&cache, 16 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&context, 16 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&aggregate, 16 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&construction, 16 * 1024 * 1024, &aggregate));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, descriptor, &cache);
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
            .units         = 2,
            .abbreviations = 1,
            .dies          = 20,
            .attributes    = 30
        }
    };
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(source_request, &cache);
    CHECK(sources);
    outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_dwarf_sources_step(sources, 64);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolDwarfInfoAssociation_t association = {
        .source_scope = 0,
        .info_scope   = 0
    };
    TbSymbolDwarfSemanticsRequest_t semantic_request = {
        .sources = sources,
        .selected = {
            .backing       = backing,
            .section_index = 1,
            .unit_offset   = 0,
            .record_offset = selected_offset
        },
        .associations      = &association,
        .association_count = 1,
        .limits = {
            .scope_nodes        = 16,
            .scope_edges        = 32,
            .relationship_nodes = 16,
            .inline_facts       = 16
        }
    };
    TbSymbolDwarfSemantics_t *semantics = tb_symbol_dwarf_semantics_create(semantic_request, &context);
    CHECK(semantics);
    TbSymbolDwarfSemanticStatus_e semantic_status = TB_SYMBOL_SEMANTIC_PENDING;
    while (semantic_status == TB_SYMBOL_SEMANTIC_PENDING)
        semantic_status = tb_symbol_dwarf_semantics_step(semantics, 256);
    CHECK(semantic_status == TB_SYMBOL_SEMANTIC_READY);
    TbSymbolDwarfNamesRequest_t request = {
        .sources             = sources,
        .semantics           = semantics,
        .directory           = view,
        .string_section      = variant == NAME_MISSING_SECTION ? UINT64_MAX : 3,
        .line_string_section = UINT64_MAX,
        .offset_section      = UINT64_MAX,
        .descriptor          = descriptor,
        .text_bytes          = 1024 * 1024
    };
    TbSymbolDwarfNamesRequest_t invalid = request;
    invalid.text_bytes = 0;
    CHECK(!tb_symbol_dwarf_names_create(invalid, &construction) && !construction.used);
    invalid = request;
    invalid.descriptor = -1;
    CHECK(!tb_symbol_dwarf_names_create(invalid, &construction) && !construction.used);

    observed = &construction;
    peak     = 0;

    TbSymbolDwarfNames_t *names = tb_symbol_dwarf_names_create(request, &construction);
    CHECK(names);
    CHECK(tb_symbol_dwarf_names_step(names, 63) == TB_SYMBOL_DWARF_NAMES_INVALID);
    CHECK(tb_symbol_dwarf_names_step(names, TB_SYMBOL_FILE_WINDOW_BYTES + 1) ==
          TB_SYMBOL_DWARF_NAMES_INVALID);
    CHECK(tb_symbol_dwarf_names_progress(names) == 0);
    TbSymbolDwarfNamesStatus_e status = finish(names, 64);
    if (variant == NAME_DUPLICATE || variant == NAME_CONFLICT || variant == NAME_LANGUAGE_DUPLICATE) {
        CHECK(status == TB_SYMBOL_DWARF_NAMES_CONFLICT);
    } else if (variant == NAME_UNTERMINATED) {
        CHECK(status == TB_SYMBOL_DWARF_NAMES_MALFORMED);
    } else if (variant == NAME_MISSING_SECTION) {
        CHECK(status == TB_SYMBOL_DWARF_NAMES_DEPENDENCY);
    } else {
        TbSymbolDwarfNamesView_t result;
        CHECK((status == TB_SYMBOL_DWARF_NAMES_READY || status == TB_SYMBOL_DWARF_NAMES_PARTIAL) &&
              tb_symbol_dwarf_names_view(names, &result));
        CHECK(result.name.available && result.name.text.bytes == name_bytes);
        CHECK(!name_bytes || memcmp(result.name.text.data, image + 8192, name_bytes) == 0);
        CHECK(result.linkage.available == (variant != NAME_NO_LINKAGE));
        if (result.linkage.available) {
            CHECK(result.linkage.text.bytes == linkage_bytes);
            CHECK(!linkage_bytes || memcmp(result.linkage.text.data,
                image + 8192 + linkage_offset, linkage_bytes) == 0);
        }
        if (variant == NAME_ANONYMOUS || variant == NAME_LANGUAGE) {
            CHECK(status == TB_SYMBOL_DWARF_NAMES_PARTIAL && !result.qualified.available);
            CHECK(result.qualification_status == TB_SYMBOL_QUALIFIED_UNSUPPORTED);
            CHECK(result.qualification_failure.reason != TB_SYMBOL_QUALIFIED_NONE);
        } else if (variant == NAME_EMPTY || variant == NAME_ALL_EMPTY) {
            CHECK(status == TB_SYMBOL_DWARF_NAMES_READY && !result.qualified.available);
            CHECK(result.qualification_status == TB_SYMBOL_QUALIFIED_UNNAMED);
        } else {
            CHECK(result.qualified.available && result.qualified.text.bytes == name_bytes + 7);
            CHECK(memcmp(result.qualified.text.data, "outer::", 7) == 0);
            CHECK(memcmp(result.qualified.text.data + 7, image + 8192, name_bytes) == 0);
        }
        size_t text_bytes = result.name.text.bytes + result.qualified.text.bytes + result.linkage.text.bytes;
        size_t high_water = peak;
        uint64_t turns = tb_symbol_dwarf_names_progress(names);
        discard(names, &construction);
        names = NULL;
        if (variant == NAME_NORMAL && width == 8 && version == 5 && order == TB_SYMBOL_LITTLE_ENDIAN) {
            request.text_bytes = text_bytes;
            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names && finish(names, 257) == TB_SYMBOL_DWARF_NAMES_READY);
            discard(names, &construction);

            request.text_bytes = text_bytes - 1;
            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names && finish(names, 257) == TB_SYMBOL_DWARF_NAMES_RESOURCE);
            discard(names, &construction);

            request.text_bytes = 1024 * 1024;
            construction.limit = high_water;
            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names && finish(names, 64) == TB_SYMBOL_DWARF_NAMES_READY);
            discard(names, &construction);

            construction.limit = high_water - 1;
            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names && finish(names, 64) == TB_SYMBOL_DWARF_NAMES_RESOURCE);
            discard(names, &construction);

            construction.limit = 16 * 1024 * 1024;
            aggregate.limit = high_water - 1;
            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names && finish(names, 64) == TB_SYMBOL_DWARF_NAMES_RESOURCE);
            discard(names, &construction);

            aggregate.limit = 16 * 1024 * 1024;

            bool complete_allocations = false;
            for (long allocation = 0; allocation < 400; ++allocation) {
                fail_after = allocation;
                names = tb_symbol_dwarf_names_create(request, &construction);
                status = names ? finish(names, 64) : TB_SYMBOL_DWARF_NAMES_RESOURCE;
                fail_after = -1;
                CHECK(status == TB_SYMBOL_DWARF_NAMES_READY || status == TB_SYMBOL_DWARF_NAMES_RESOURCE);
                discard(names, &construction);
                if (status == TB_SYMBOL_DWARF_NAMES_READY) {
                    complete_allocations = true;
                    break;
                }
            }
            CHECK(complete_allocations);

            for (uint64_t stop = 0; stop <= turns; ++stop) {
                names = tb_symbol_dwarf_names_create(request, &construction);
                CHECK(names);
                status = TB_SYMBOL_DWARF_NAMES_PENDING;
                for (uint64_t turn = 0; turn < stop && status == TB_SYMBOL_DWARF_NAMES_PENDING; ++turn)
                    status = step(names, 64);
                if (status == TB_SYMBOL_DWARF_NAMES_PENDING) {
                    CHECK(tb_symbol_dwarf_names_cancel(names));
                    CHECK(step(names, 64) == TB_SYMBOL_DWARF_NAMES_CANCELLED);
                }
                discard(names, &construction);
            }

            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names);
            read_error = EIO;
            CHECK(finish(names, 64) == TB_SYMBOL_DWARF_NAMES_OPERATIONAL);
            discard(names, &construction);

            names = tb_symbol_dwarf_names_create(request, &construction);
            CHECK(names);
            /* Interrupted reads must not manufacture watchdog progress. */
            blocked = true;
            stalls = 0;
            for (unsigned turn = 0; turn < 10000 && !stalls; ++turn)
                CHECK(step(names, 64) == TB_SYMBOL_DWARF_NAMES_PENDING);
            CHECK(stalls);
            uint64_t before = tb_symbol_dwarf_names_progress(names);
            CHECK(step(names, 64) == TB_SYMBOL_DWARF_NAMES_PENDING);
            CHECK(tb_symbol_dwarf_names_progress(names) == before);
            blocked = false;
            CHECK(finish(names, 64) == TB_SYMBOL_DWARF_NAMES_READY);
            discard(names, &construction);
            names = NULL;
        }
    }
    discard(names, &construction);
    CHECK(!aggregate.used);
    observed = NULL;
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_semantics_discard(semantics))
        CHECK(++cleanup < 100);
    cleanup = 0;
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 100);
    tb_symbol_sections_destroy(directory);
    CHECK(!cache.used && !context.used && close(descriptor) == 0 && unlink(temporary) == 0);
}


int main(void)
{
    for (width = 4; width <= 8; width += 4) {
        for (version = 4; version <= 5; ++version) {
            for (unsigned endian = 0; endian < 2; ++endian) {
                order = endian == 0 ? TB_SYMBOL_LITTLE_ENDIAN : TB_SYMBOL_BIG_ENDIAN;
                for (unsigned variant = NAME_NORMAL; variant <= NAME_ALL_EMPTY; ++variant)
                    run((NameFixture_e)variant);
            }
        }
    }
    width = 8;
    version = 5;
    order = TB_SYMBOL_BIG_ENDIAN;
    run(NAME_LONG);
    return 0;
}
