#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Frozen fixture descriptors. */
#include "symbol/elf_catalog.h"
#include "../support/check.h"

#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned char image[131072];
static unsigned width;
static bool big_endian;
static size_t long_bytes;
static unsigned allocations;
static unsigned fail_at;
static unsigned reads;
static size_t allowance = 65536;
static bool fail_read;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__wrap_malloc(size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);
ssize_t __real_pread(int descriptor, void *bytes, size_t length, off_t offset);
ssize_t __wrap_pread(int descriptor, void *bytes, size_t length, off_t offset);

void *__wrap_malloc(size_t bytes)
{
    return ++allocations == fail_at ? NULL : __real_malloc(bytes);
}


void *__wrap_calloc(size_t count, size_t bytes)
{
    return ++allocations == fail_at ? NULL : __real_calloc(count, bytes);
}


ssize_t __wrap_pread(int descriptor, void *bytes, size_t length, off_t offset)
{
    ++reads;
    CHECK(length <= allowance);
    if (fail_read) {
        fail_read = false;
        errno = EIO;
        return -1;
    }

    return __real_pread(descriptor, bytes, length, offset);
}


static void put(size_t offset, unsigned bytes, uint64_t value)
{
    CHECK(offset <= sizeof(image) && bytes <= sizeof(image) - offset);
    for (unsigned i = 0; i < bytes; ++i)
        image[offset + (big_endian ? bytes - i - 1 : i)] = (unsigned char)(value >> (i * 8));
}


static size_t section_offset(unsigned index)
{
    return 128 + (size_t)index * (width == 4 ? 40 : 64);
}


static void section(unsigned index, uint32_t type, uint64_t offset, uint64_t bytes)
{
    size_t at = section_offset(index);
    put(at + 4, 4, type);
    put(at + (width == 4 ? 16 : 24), width, offset);
    put(at + (width == 4 ? 20 : 32), width, bytes);
    put(at + (width == 4 ? 32 : 48), width, 1);
}


static void symbol(unsigned index, unsigned type, uint16_t reference, uint32_t name)
{
    size_t at = 2048 + (size_t)index * (width == 4 ? 16 : 24);
    put(at, 4, name);
    put(at + (width == 4 ? 12 : 4), 1, ELF64_ST_INFO(index < 5 ? STB_LOCAL : STB_GLOBAL, type));
    put(at + (width == 4 ? 14 : 6), 2, reference);
    put(at + (width == 4 ? 4 : 8), width, 0x1000 + index);
    put(at + (width == 4 ? 8 : 16), width, 4);
}


static void fixture(bool long_name)
{
    memset(image, 0, sizeof(image));
    long_bytes = long_name ? 70000 : 300;
    memcpy(image, ELFMAG, SELFMAG);
    image[EI_CLASS] = width == 4 ? ELFCLASS32 : ELFCLASS64;
    image[EI_DATA] = big_endian ? ELFDATA2MSB : ELFDATA2LSB;
    image[EI_VERSION] = EV_CURRENT;
    put(16, 2, ET_EXEC);
    put(18, 2, EM_RISCV);
    put(20, 4, EV_CURRENT);
    put(width == 4 ? 32 : 40, width, 128);
    put(width == 4 ? 40 : 52, 2, width == 4 ? 52 : 64);
    put(width == 4 ? 46 : 58, 2, width == 4 ? 40 : 64);
    put(width == 4 ? 48 : 60, 2, 5);

    size_t stride = width == 4 ? 16 : 24;
    section(1, SHT_SYMTAB, 2048, 12 * stride);
    section(2, SHT_STRTAB, 8192, long_bytes + 12);
    section(3, SHT_PROGBITS, 4096, 16);
    section(4, SHT_DYNSYM, 3072, 12 * stride);
    const unsigned tables[] = {1, 4};
    for (unsigned i = 0; i < 2; ++i) {
        size_t at = section_offset(tables[i]);
        put(at + (width == 4 ? 24 : 40), 4, 2);
        put(at + (width == 4 ? 28 : 44), 4, 5);
        put(at + (width == 4 ? 36 : 56), width, stride);
    }
    memset(image + 8193, 'a', long_bytes);
    image[8193 + long_bytes - 1] = 'b';
    memcpy(image + 8194 + long_bytes, "main\0data\0", 10);
    uint32_t main_name = (uint32_t)long_bytes + 2;
    symbol(1, STT_OBJECT, 3, 1);
    symbol(2, STT_TLS, 3, main_name + 5);
    symbol(3, STT_SECTION, 3, 0);
    symbol(4, STT_FUNC, 3, 0);
    symbol(5, STT_FUNC, 3, main_name);
    symbol(6, STT_OBJECT, SHN_UNDEF, main_name);
    symbol(7, STT_OBJECT, SHN_ABS, main_name);
    symbol(8, STT_OBJECT, SHN_COMMON, main_name);
    symbol(9, STT_NOTYPE, 3, main_name);
    symbol(10, 10, 3, main_name);
    symbol(11, STT_FILE, 3, main_name);
    memcpy(image + 3072, image + 2048, 12 * stride);
}


typedef struct {
    TbSymbolBudget_t            aggregate;
    TbSymbolBudget_t            directory_account;
    TbSymbolBudget_t            construction;
    TbSymbolBudget_t            index_account;
    TbSymbolSections_t         *sections;
    TbSymbolElfCatalogRequest_t request;
    int                         descriptor;
    size_t                      peak_construction;
    char                        path[64];
} Setup_t;

static Setup_t *setup(unsigned provenance)
{
    Setup_t *result = calloc(1, sizeof(*result));
    CHECK(result && tb_symbol_budget_init(&result->aggregate, 8 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&result->directory_account, 2 * 1024 * 1024, &result->aggregate));
    CHECK(tb_symbol_budget_init_child(&result->construction, 2 * 1024 * 1024, &result->aggregate));
    CHECK(tb_symbol_budget_init_child(&result->index_account, 2 * 1024 * 1024, &result->aggregate));
    memcpy(result->path, "/tmp/tb-elf-catalog-XXXXXX", sizeof("/tmp/tb-elf-catalog-XXXXXX"));
    int writer = mkstemp(result->path);
    CHECK(writer >= 0 && write(writer, image, sizeof(image)) == (ssize_t)sizeof(image));
    CHECK(fchmod(writer, 0400) == 0 && close(writer) == 0);
    result->descriptor = open(result->path, O_RDONLY | O_CLOEXEC);
    struct stat info;
    CHECK(result->descriptor >= 0 && fstat(result->descriptor, &info) == 0);
    TbSymbolStorageInfo_t backing = {
        .key = {
            .device = (uint64_t)info.st_dev,
            .inode  = (uint64_t)info.st_ino
        },
        .bytes = (uint64_t)info.st_size
    };
    result->sections = tb_symbol_sections_create(backing, result->descriptor, &result->directory_account);
    CHECK(result->sections);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    allowance = 65536;
    for (unsigned i = 0; i < 100000 && outcome == TB_SYMBOL_PENDING; ++i)
        outcome = tb_symbol_sections_step(result->sections, 257);
    CHECK(outcome == TB_SYMBOL_SUCCESS);

    result->request = (TbSymbolElfCatalogRequest_t) {
        .capture = {
            .context          = 9,
            .revision         = 2,
            .content          = 55,
            .content_revision = 3,
            .slot             = 4,
            .backing          = backing
        },
        .origin = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .origin_path = {
            .data  = (const unsigned char *)"primary.elf",
            .bytes = 11
        },
        .descriptor  = result->descriptor,
        .provenance  = provenance,
        .entry_limit = provenance == 6 ? 24 : 12
    };
    CHECK(tb_symbol_sections_view(result->sections, &result->request.directory));

    return result;
}


static void cleanup(Setup_t *state)
{
    CHECK(!state->construction.used && !state->index_account.used);
    tb_symbol_sections_destroy(state->sections);
    CHECK(!state->directory_account.used && !state->aggregate.used);
    CHECK(close(state->descriptor) == 0 && unlink(state->path) == 0);
    free(state);
}


static TbSymbolElfCatalog_t *create(Setup_t *state)
{
    unsigned before = reads;
    TbSymbolElfCatalog_t *catalog = tb_symbol_elf_catalog_create(state->request,
        (TbSymbolElfCatalogBudgets_t) {
            .construction = &state->construction,
            .index        = &state->index_account
        });
    CHECK(before == reads);

    return catalog;
}


static TbSymbolOutcome_e finish(TbSymbolElfCatalog_t *catalog, Setup_t *state)
{
    CHECK(catalog);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    TbSymbolElfCatalogCoverage_t coverage = {
        .definitions = 999
    };
    for (unsigned i = 0; i < 2000000 && outcome == TB_SYMBOL_PENDING; ++i) {
        CHECK(!tb_symbol_elf_catalog_take_index(catalog));
        CHECK(!tb_symbol_elf_catalog_coverage(catalog, &coverage) && coverage.definitions == 999);
        uint64_t before = tb_symbol_elf_catalog_progress(catalog);
        CHECK(tb_symbol_elf_catalog_step(catalog, 0) == TB_SYMBOL_MALFORMED &&
              tb_symbol_elf_catalog_progress(catalog) == before);
        allowance = i % 3 == 0 ? 64 : i % 3 == 1 ? 65536 : 257;
        outcome = tb_symbol_elf_catalog_step(catalog, allowance);
        if (state->construction.used > state->peak_construction)
            state->peak_construction = state->construction.used;
        CHECK(state->aggregate.used == state->directory_account.used +
              state->construction.used + state->index_account.used);
        CHECK(tb_symbol_elf_catalog_progress(catalog) >= before &&
              tb_symbol_elf_catalog_progress(catalog) - before <= 1);
    }
    CHECK(outcome != TB_SYMBOL_PENDING);

    return outcome;
}


static void normal(void)
{
    for (width = 4; width <= 8; width += 4) {
        for (unsigned endian = 0; endian < 2; ++endian) {
            big_endian = endian != 0;
            fixture(true);
            for (unsigned mask = 2; mask <= 6; mask += 2) {
                Setup_t *state = setup(mask);
                TbSymbolElfCatalog_t *catalog = create(state);
                CHECK(finish(catalog, state) == TB_SYMBOL_SUCCESS);
                TbSymbolElfCatalogCoverage_t coverage;
                CHECK(tb_symbol_elf_catalog_coverage(catalog, &coverage));
                unsigned tables = mask == 6 ? 2 : 1;
                CHECK(coverage.selected_tables == tables && coverage.validated_tables == tables &&
                      !coverage.unsupported_tables && coverage.raw_entries == tables * 12);
                CHECK(coverage.definitions == tables * 4 && coverage.tls_definitions == tables &&
                      coverage.undefined_entries == tables * 2 && coverage.special_entries == tables * 2 &&
                      coverage.untyped_entries == tables && coverage.other_entries == tables * 2 &&
                      coverage.unsupported_entries == tables);
                TbSymbolIndex_t *index = tb_symbol_elf_catalog_take_index(catalog);
                CHECK(index && !tb_symbol_elf_catalog_take_index(catalog));
                tb_symbol_elf_catalog_destroy(catalog);
                CHECK(!state->construction.used && tb_symbol_index_count(index) == tables * 4);
                unsigned long_names = 0;
                unsigned unnamed = 0;
                for (size_t i = 0; i < tb_symbol_index_count(index); ++i) {
                    TbSymbolIndexRecord_t record;
                    CHECK(tb_symbol_index_record(index, i, &record));
                    CHECK(record.identity.content_id == 55 && !record.identity.unit_offset &&
                          record.role == TB_SYMBOL_ROLE_DEFINITION);
                    CHECK(record.identity.section_index == 1 || record.identity.section_index == 4);
                    CHECK(record.identity.kind == (record.identity.section_index == 1 ?
                          TB_SYMBOL_RECORD_SYMTAB : TB_SYMBOL_RECORD_DYNSYM));
                    CHECK(!record.fields[TB_SYMBOL_INDEX_NAME].available &&
                          !record.fields[TB_SYMBOL_INDEX_QUALIFIED].available &&
                          !record.fields[TB_SYMBOL_INDEX_SOURCE_PATH].available);
                    TbSymbolIndexText_t name = record.fields[TB_SYMBOL_INDEX_LINKAGE];
                    if (name.text.bytes == long_bytes) {
                        ++long_names;
                        CHECK(name.available && memcmp(name.text.data, image + 8193, long_bytes) == 0);
                    }
                    if (!name.available)
                        ++unnamed;
                }
                CHECK(long_names == tables && unnamed == tables);
                tb_symbol_index_destroy(index);
                cleanup(state);
            }
        }
    }
}


static void coverage_and_failure(void)
{
    width = 8;
    big_endian = false;
    for (unsigned mode = 0; mode < 6; ++mode) {
        fixture(false);
        if (mode == 0)
            put(section_offset(4) + 8, 8, SHF_COMPRESSED);
        else if (mode == 1)
            put(section_offset(4) + 56, 8, 32);
        else if (mode == 2)
            put(section_offset(2) + 8, 8, SHF_COMPRESSED);
        else if (mode == 3)
            put(3072 + 5 * 24, 4, UINT32_MAX);
        else if (mode == 4)
            put(section_offset(4) + 56, 8, 8);
        else {
            put(section_offset(1) + 4, 4, SHT_PROGBITS);
            put(section_offset(4) + 4, 4, SHT_PROGBITS);
        }
        Setup_t *state = setup(6);
        TbSymbolElfCatalog_t *catalog = create(state);
        TbSymbolOutcome_e outcome = finish(catalog, state);
        if (mode < 3) {
            TbSymbolElfCatalogCoverage_t coverage;
            CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_elf_catalog_coverage(catalog, &coverage));
            CHECK(coverage.selected_tables == 2 && coverage.unsupported_tables == (mode == 2 ? 2 : 1) &&
                  coverage.validated_tables == (mode == 2 ? 0 : 1));
            TbSymbolIndex_t *index = tb_symbol_elf_catalog_take_index(catalog);
            CHECK(index && tb_symbol_index_count(index) == (mode == 2 ? 0 : 4));
            tb_symbol_index_destroy(index);
        } else if (mode < 5) {
            CHECK(outcome == TB_SYMBOL_MALFORMED && !tb_symbol_elf_catalog_take_index(catalog));
            TbSymbolElfCatalogFailure_t failure = tb_symbol_elf_catalog_failure(catalog);
            CHECK(failure.section == 4 && failure.reason == (mode == 3 ?
                  TB_SYMBOL_ELF_CATALOG_SYMBOLS : TB_SYMBOL_ELF_CATALOG_TABLE));
            CHECK(failure.entry == (mode == 3 ? 5 : UINT64_MAX));
        } else {
            TbSymbolElfCatalogCoverage_t coverage;
            CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_elf_catalog_coverage(catalog, &coverage));
            CHECK(!coverage.selected_tables && !coverage.unsupported_tables && !coverage.raw_entries);
            TbSymbolIndex_t *index = tb_symbol_elf_catalog_take_index(catalog);
            CHECK(index && !tb_symbol_index_count(index));
            tb_symbol_index_destroy(index);
        }
        tb_symbol_elf_catalog_destroy(catalog);
        cleanup(state);
    }

    fixture(false);
    Setup_t *state = setup(6);
    --state->request.entry_limit;
    reads = 0;
    TbSymbolElfCatalog_t *catalog = create(state);
    CHECK(finish(catalog, state) == TB_SYMBOL_RESOURCE_FAILURE && reads == 0);
    tb_symbol_elf_catalog_destroy(catalog);
    ++state->request.entry_limit;
    catalog = create(state);
    fail_read = true;
    CHECK(finish(catalog, state) == TB_SYMBOL_OPERATIONAL_FAILURE &&
          !tb_symbol_elf_catalog_take_index(catalog));
    CHECK(tb_symbol_elf_catalog_failure(catalog).reason == TB_SYMBOL_ELF_CATALOG_SYMBOLS);
    tb_symbol_elf_catalog_destroy(catalog);

    int duplicate = dup(state->descriptor);
    CHECK(duplicate >= 0 && !(fcntl(duplicate, F_GETFD) & FD_CLOEXEC));
    state->request.descriptor = duplicate;
    catalog = create(state);
    CHECK(finish(catalog, state) == TB_SYMBOL_UNSUPPORTED && !tb_symbol_elf_catalog_take_index(catalog));
    CHECK(tb_symbol_elf_catalog_failure(catalog).symbols.reason == TB_SYMBOL_SYMBOLS_READ);
    tb_symbol_elf_catalog_destroy(catalog);
    CHECK(close(duplicate) == 0);
    state->request.descriptor = state->descriptor;
    state->request.provenance = TB_SYMBOL_SEARCH_DWARF;
    CHECK(!create(state));
    state->request.provenance = 6;
    state->request.entry_limit = 0;
    CHECK(!create(state));
    state->request.entry_limit = 24;
    ++state->request.capture.backing.key.inode;
    CHECK(!create(state));
    cleanup(state);
}


static void ownership(void)
{
    fixture(false);
    Setup_t *state = setup(6);
    bool reached_success = false;
    for (unsigned fail = 1; fail < 40; ++fail) {
        allocations = 0;
        fail_at = fail;
        TbSymbolElfCatalog_t *catalog = create(state);
        TbSymbolOutcome_e outcome = catalog ? finish(catalog, state) : TB_SYMBOL_RESOURCE_FAILURE;
        fail_at = 0;
        CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE || outcome == TB_SYMBOL_SUCCESS);
        tb_symbol_elf_catalog_destroy(catalog);
        CHECK(!state->construction.used && !state->index_account.used);
        if (outcome == TB_SYMBOL_SUCCESS) {
            reached_success = true;
            break;
        }
    }
    CHECK(reached_success);

    for (unsigned turn = 0; turn < 16; ++turn) {
        TbSymbolElfCatalog_t *catalog = create(state);
        CHECK(catalog);
        for (unsigned i = 0; i < turn * 100; ++i) {
            allowance = 64;
            TbSymbolOutcome_e outcome = tb_symbol_elf_catalog_step(catalog, 64);
            if (outcome == TB_SYMBOL_SUCCESS)
                break;
            CHECK(outcome == TB_SYMBOL_PENDING);
        }
        TbSymbolIndex_t *index = tb_symbol_elf_catalog_take_index(catalog);
        if (index) {
            CHECK(!tb_symbol_elf_catalog_cancel(catalog));
            tb_symbol_index_destroy(index);
        } else {
            CHECK(tb_symbol_elf_catalog_cancel(catalog) && !tb_symbol_elf_catalog_cancel(catalog));
            CHECK(tb_symbol_elf_catalog_step(catalog, 64) == TB_SYMBOL_CANCELLED);
        }
        tb_symbol_elf_catalog_destroy(catalog);
        CHECK(!state->construction.used && !state->index_account.used);
    }

    state->peak_construction = 0;
    state->request.entry_limit = SIZE_MAX;
    TbSymbolElfCatalog_t *catalog = create(state);
    CHECK(finish(catalog, state) == TB_SYMBOL_SUCCESS);
    size_t peak = state->peak_construction;
    tb_symbol_elf_catalog_destroy(catalog);
    state->construction.limit = peak;
    catalog = create(state);
    CHECK(finish(catalog, state) == TB_SYMBOL_SUCCESS);
    tb_symbol_elf_catalog_destroy(catalog);
    state->construction.limit = peak - 1;
    catalog = create(state);
    CHECK(finish(catalog, state) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_elf_catalog_destroy(catalog);
    state->construction.limit = 2 * 1024 * 1024;
    catalog = create(state);
    size_t limit = state->construction.limit;
    state->construction.limit = state->construction.used;
    CHECK(finish(catalog, state) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_elf_catalog_destroy(catalog);
    state->construction.limit = limit;
    state->index_account.limit = 1;
    catalog = create(state);
    CHECK(finish(catalog, state) == TB_SYMBOL_RESOURCE_FAILURE);
    tb_symbol_elf_catalog_destroy(catalog);
    cleanup(state);
}


int main(void)
{
    normal();
    coverage_and_failure();
    ownership();
    puts("PASS ELF discovery catalogs, full names, coverage and ownership");

    return EXIT_SUCCESS;
}
