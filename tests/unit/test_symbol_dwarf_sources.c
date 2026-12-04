#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_sources.h"
#include "../support/check.h"

#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned char image[16384];
static unsigned width;
static TbSymbolByteOrder_e order;
static size_t lengths[3];
static long fail_after = -1;
static int read_error;
static size_t inspected;
static char retained_path[64];
static TbSymbolBudget_t *observed;
static size_t peak;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
ssize_t __real_pread(int fd, void *buffer, size_t bytes, off_t offset);
void *__wrap_malloc(size_t size);
void *__wrap_calloc(size_t count, size_t size);
ssize_t __wrap_pread(int fd, void *buffer, size_t bytes, off_t offset);

void *__wrap_malloc(size_t size)
{
    if (observed && observed->used > peak)
        peak = observed->used;
    return fail_after >= 0 && fail_after-- == 0 ? NULL : __real_malloc(size);
}


void *__wrap_calloc(size_t count, size_t size)
{
    if (observed && observed->used > peak)
        peak = observed->used;
    return fail_after >= 0 && fail_after-- == 0 ? NULL : __real_calloc(count, size);
}


ssize_t __wrap_pread(int fd, void *buffer, size_t bytes, off_t offset)
{
    inspected += bytes;
    CHECK(inspected <= 64);
    if (read_error) {
        errno = read_error;
        read_error = 0;
        return -1;
    }
    return __real_pread(fd, buffer, bytes, offset);
}


static void put(size_t at, unsigned bytes, uint64_t value)
{
    CHECK(bytes <= 8 && at + bytes <= sizeof(image));
    for (unsigned i = 0; i < bytes; ++i) {
        unsigned index = order == TB_SYMBOL_LITTLE_ENDIAN ? i : bytes - 1 - i;
        image[at + index] = (unsigned char)(value >> (8 * i));
    }
}


static void section(unsigned index, uint64_t offset, uint64_t bytes)
{
    size_t at = 128 + index * (width == 4 ? 40U : 64U);
    put(at + 4, 4, SHT_PROGBITS);
    put(at + (width == 4 ? 16 : 24), width, offset);
    put(at + (width == 4 ? 20 : 32), width, bytes);
    put(at + (width == 4 ? 32 : 48), width, 1);
}


static uint64_t append(unsigned scope, unsigned version, unsigned offsets, unsigned kind, uint64_t signature)
{
    size_t start = 1024 + scope * 2048 + lengths[scope];
    unsigned initial = offsets == 4 ? 4 : 12;
    unsigned base = version == 5 ? 4 + offsets : 3 + offsets;
    unsigned header = initial + base + (kind == 2 ? 8 + offsets : 0);
    unsigned total = header + 4;
    if (offsets == 4) {
        put(start, 4, total - 4);
    } else {
        put(start, 4, UINT32_MAX);
        put(start + 4, 8, total - 12);
    }
    put(start + initial, 2, version);
    if (version == 5) {
        put(start + initial + 2, 1, kind);
        put(start + initial + 3, 1, width);
        put(start + initial + 4, offsets, 0);
    } else {
        put(start + initial + 2, offsets, 0);
        put(start + initial + 2 + offsets, 1, width);
    }
    if (kind == 2) {
        put(start + initial + base, 8, signature);
        put(start + initial + base + 8, offsets, header + 1);
    }
    image[start + header] = kind == 2 ? 3 : kind == 3 ? 2 : 1;
    image[start + header + 1] = 4;
    image[start + header + 2] = 'T';
    /* The root has children; the child has a one-byte DW_FORM_data1 attribute. */
    image[start + header + 3] = 0;
    uint64_t die = lengths[scope] + header + 1;
    lengths[scope] += total;
    section(scope + 1, 1024 + scope * 2048, lengths[scope]);
    return die;
}


static void fixture(bool duplicate_signature, bool unknown)
{
    memset(image, 0, sizeof(image));
    memset(lengths, 0, sizeof(lengths));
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
    put(width == 4 ? 48 : 60, 2, 5);

    (void)append(0, 4, 4, 1, 0);
    (void)append(0, 4, 8, 3, 0);
    (void)append(0, 5, 4, 1, 0);
    (void)append(1, 4, 8, 2, 0x1234);
    (void)append(2, 5, 4, 2, duplicate_signature ? 0x1234 : 0x5678);
    if (unknown)
        put(1024 + 4, 2, 6);

    const unsigned char abbreviations[] = {
        1, 0x11, 1, 0, 0, 2, 0x3c, 1, 0, 0, 3, 0x41, 1, 0, 0,
        4, 0x24, 0, 0x0b, 0x0b, 0, 0, 0
    };
    memcpy(image + 8192, abbreviations, sizeof(abbreviations));
    section(4, 8192, sizeof(abbreviations));
}


static int frozen(TbSymbolStorageInfo_t *backing)
{
    char path[] = "/tmp/tb-dwarf-sources-XXXXXX";
    int writer = mkstemp(path);
    CHECK(writer >= 0 && write(writer, image, sizeof(image)) == (ssize_t)sizeof(image));
    CHECK(fchmod(writer, 0400) == 0 && close(writer) == 0);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    CHECK(fd >= 0 && strlen(path) < sizeof(retained_path));
    strcpy(retained_path, path);
    struct stat info;
    CHECK(fstat(fd, &info) == 0);
    *backing = (TbSymbolStorageInfo_t) {
        .key = {
            .device = (uint64_t)info.st_dev,
            .inode  = (uint64_t)info.st_ino
        },
        .bytes = sizeof(image)
    };
    return fd;
}


static TbSymbolOutcome_e complete(TbSymbolDwarfSources_t *sources)
{
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 100000 && outcome == TB_SYMBOL_PENDING; ++i) {
        CHECK(!tb_symbol_dwarf_sources_ready(sources));
        inspected = 0;
        outcome = tb_symbol_dwarf_sources_step(sources, 64);
    }
    CHECK(outcome != TB_SYMBOL_PENDING);
    return outcome;
}


static TbSymbolReferenceStatus_e lookup_complete(TbSymbolDwarfSourceLookup_t *lookup)
{
    TbSymbolReferenceStatus_e status = TB_SYMBOL_REFERENCE_PENDING;
    for (unsigned i = 0; i < 10000 && status == TB_SYMBOL_REFERENCE_PENDING; ++i)
        status = tb_symbol_dwarf_source_lookup_step(lookup, 1);
    CHECK(status != TB_SYMBOL_REFERENCE_PENDING);
    return status;
}


static void discard(TbSymbolDwarfSources_t *sources, TbSymbolBudget_t *budget)
{
    unsigned calls = 0;
    while (!tb_symbol_dwarf_sources_discard(sources)) {
        CHECK(++calls < 100);
        CHECK(!tb_symbol_dwarf_sources_ready(sources));
    }
    CHECK(budget->used == 0);
}


static void run(bool duplicate_signature, bool unknown, unsigned fault)
{
    fixture(duplicate_signature, unknown);
    if (fault == 1)
        image[1024 + 2 * 2048 + lengths[2] - 1] = 4;
    if (fault == 2)
        image[8192 + 19] = 0x7f;
    if (fault == 3)
        put(128 + (width == 4 ? 40U : 64U) + 8, width, SHF_COMPRESSED);

    if (fault == 5)
        image[1024 + 2 * 2048 + 24] = 4;

    TbSymbolStorageInfo_t backing;
    int fd = frozen(&backing);
    TbSymbolBudget_t directory_budget;
    TbSymbolBudget_t cache;
    CHECK(tb_symbol_budget_init(&directory_budget, 8 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&cache, 16 * 1024 * 1024));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, fd, &directory_budget);
    CHECK(directory);
    TbSymbolOutcome_e status = TB_SYMBOL_PENDING;
    while (status == TB_SYMBOL_PENDING) {
        inspected = 0;
        status = tb_symbol_sections_step(directory, 64);
    }
    TbSymbolSectionsView_t view;
    CHECK(status == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(directory, &view));
    TbSymbolDwarfSourceSelection_t selections[] = {
        {
            .section_index  = 1,
            .abbrev_section = 4,
            .kind           = TB_SYMBOL_DWARF_INFO
        },
        {
            .section_index  = 2,
            .abbrev_section = 4,
            .kind           = TB_SYMBOL_DWARF_TYPES
        },
        {
            .section_index  = 3,
            .abbrev_section = 4,
            .kind           = TB_SYMBOL_DWARF_INFO
        }
    };
    TbSymbolDwarfSourcesRequest_t request = {
        .capture = {
            .context          = 1,
            .revision         = 1,
            .content          = 1,
            .content_revision = 1,
            .slot             = 1,
            .backing          = backing
        },
        .directory  = view,
        .selections = selections,
        .count      = 3,
        .descriptor = fd,
        .limits = {
            .scopes        = 3,
            .units         = 5,
            .abbreviations = 2,
            .dies          = 10,
            .attributes    = 5
        }
    };
    TbSymbolDwarfSourcesRequest_t invalid = request;
    invalid.limits.dies = 0;
    CHECK(!tb_symbol_dwarf_sources_create(invalid, &cache) && !cache.used);
    invalid = request;
    --invalid.limits.scopes;
    CHECK(!tb_symbol_dwarf_sources_create(invalid, &cache) && !cache.used);
    invalid = request;
    ++invalid.capture.backing.key.inode;
    CHECK(!tb_symbol_dwarf_sources_create(invalid, &cache) && !cache.used);

    observed = &cache;
    peak = 0;
    if (fault == 4)
        CHECK(fcntl(fd, F_SETFD, 0) == 0);
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(request, &cache);
    CHECK(sources);
    if (fault) {
        TbSymbolOutcome_e outcome = complete(sources);
        if (fault == 1 || fault == 4) {
            CHECK(outcome == (fault == 1 ? TB_SYMBOL_MALFORMED : TB_SYMBOL_UNSUPPORTED));
            CHECK(!tb_symbol_dwarf_sources_ready(sources));
            TbSymbolDwarfSourceFailure_t failure = tb_symbol_dwarf_sources_failure(sources);
            CHECK(failure.reason == (fault == 1 ? TB_SYMBOL_SOURCE_DIES : TB_SYMBOL_SOURCE_HEADERS));
        } else {
            TbSymbolDwarfSourceCoverage_t limited;
            CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_dwarf_sources_coverage(sources, &limited));
            if (fault == 2) {
                CHECK(limited.unsupported_units == 5 && !limited.available_units);
                TbSymbolDwarfSourceView_t unit;
                CHECK(tb_symbol_dwarf_sources_unit(sources, 0, &unit));
                CHECK(unit.abbreviation_failure.reason == TB_SYMBOL_ABBREV_FORM);
            } else if (fault == 5) {
                CHECK(limited.unsupported_units == 1 && limited.available_units == 4);
                TbSymbolDwarfSourceView_t unit;
                CHECK(tb_symbol_dwarf_sources_unit(sources, 4, &unit));
                CHECK(unit.die_failure.reason == TB_SYMBOL_DIES_ROOT);
            } else {
                CHECK(limited.unsupported_scopes == 1 && limited.available_units == 2);
                TbSymbolDwarfSourceScope_t scope;
                CHECK(tb_symbol_dwarf_sources_scope(sources, 0, &scope));
                CHECK(scope.failure.reason == TB_SYMBOL_UNITS_SECTION);
            }
            TbSymbolReference_t reference = {
                .backing = backing,
                .kind    = TB_SYMBOL_REFERENCE_SIGNATURE,
                .value   = fault == 5 ? 0x5678 : 0x1234
            };
            TbSymbolDwarfSourceLookup_t lookup;
            CHECK(tb_symbol_dwarf_source_type_init(&lookup, sources, reference) ==
                  TB_SYMBOL_REFERENCE_PENDING);
            CHECK(lookup_complete(&lookup) == (fault != 3 ? TB_SYMBOL_REFERENCE_UNSUPPORTED :
                                                                         TB_SYMBOL_REFERENCE_COVERAGE));
        }
        discard(sources, &cache);
        observed = NULL;
        tb_symbol_sections_destroy(directory);
        CHECK(directory_budget.used == 0 && close(fd) == 0 && unlink(retained_path) == 0);
        return;
    }
    CHECK(complete(sources) == TB_SYMBOL_SUCCESS);
    size_t construction_peak = peak;
    uint64_t construction_turns = tb_symbol_dwarf_sources_progress(sources);
    TbSymbolDwarfSourceCoverage_t coverage;
    CHECK(tb_symbol_dwarf_sources_coverage(sources, &coverage));
    CHECK(coverage.units == 5 && coverage.abbreviations == 2);
    CHECK(coverage.available_units == (unknown ? 4U : 5U));
    CHECK(coverage.unsupported_units == (unknown ? 1U : 0U));
    const TbSymbolAbbrev_t *shared = NULL;
    for (size_t i = 0; i < coverage.units; ++i) {
        TbSymbolDwarfSourceView_t unit;
        CHECK(tb_symbol_dwarf_sources_unit(sources, i, &unit));
        if (unit.availability != TB_SYMBOL_SOURCE_AVAILABLE)
            continue;
        if (i == 0)
            shared = unit.abbrev;
        if (!unknown && (i == 1 || i == 3))
            CHECK(unit.abbrev == shared);
        if (!unknown && (i == 2 || i == 4))
            CHECK(unit.abbrev != shared);
        for (uint64_t die = 0; die < unit.tree.count; ++die) {
            TbSymbolReferenceTarget_t key = {
                .backing       = backing,
                .section_index = unit.units.section_index,
                .unit_offset   = unit.tree.unit_offset,
                .record_offset = unit.tree.entries[die].offset,
                .entry_index   = UINT64_MAX
            };
            TbSymbolDwarfSourceLookup_t lookup;
            CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, key) == TB_SYMBOL_REFERENCE_PENDING);
            CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_FOUND);
            TbSymbolDwarfSourceView_t found;
            TbSymbolReferenceTarget_t target;
            CHECK(tb_symbol_dwarf_source_lookup_view(&lookup, &found, &target));
            CHECK(target.entry_index == die && found.tree.entries == unit.tree.entries);
        }
    }
    TbSymbolReference_t reference = {
        .backing = backing,
        .kind    = TB_SYMBOL_REFERENCE_SIGNATURE,
        .value   = 0x1234
    };
    TbSymbolDwarfSourceLookup_t lookup;
    CHECK(tb_symbol_dwarf_source_type_init(&lookup, sources, reference) == TB_SYMBOL_REFERENCE_PENDING);
    CHECK(lookup_complete(&lookup) == (duplicate_signature ? TB_SYMBOL_REFERENCE_CONFLICT :
          unknown ? TB_SYMBOL_REFERENCE_COVERAGE : TB_SYMBOL_REFERENCE_FOUND));
    reference.value = 0x9999;
    CHECK(tb_symbol_dwarf_source_type_init(&lookup, sources, reference) == TB_SYMBOL_REFERENCE_PENDING);
    CHECK(lookup_complete(&lookup) ==
          (unknown ? TB_SYMBOL_REFERENCE_COVERAGE : TB_SYMBOL_REFERENCE_MISSING_TYPE));
    if (!unknown && !duplicate_signature) {
        TbSymbolDwarfSourceScope_t scope;
        CHECK(tb_symbol_dwarf_sources_scope(sources, 0, &scope));
        TbSymbolDwarfSourceView_t first;
        CHECK(tb_symbol_dwarf_sources_unit(sources, 0, &first));
        TbSymbolReference_t info_reference = {
            .backing = backing,
            .kind    = TB_SYMBOL_REFERENCE_INFO,
            .value   = first.tree.entries[1].offset
        };
        TbSymbolReferenceNeed_t need;
        CHECK(tb_symbol_reference_info(info_reference, scope.units, &need) == TB_SYMBOL_REFERENCE_READY);
        TbSymbolReferenceTarget_t key = {
            .backing       = backing,
            .section_index = need.section_index,
            .unit_offset   = need.unit_offset,
            .record_offset = need.record_offset
        };
        CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, key) == TB_SYMBOL_REFERENCE_PENDING);
        CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_FOUND);
        TbSymbolDwarfSourceLookup_t unchanged = lookup;
        CHECK(tb_symbol_dwarf_source_lookup_step(&lookup, 0) == TB_SYMBOL_REFERENCE_INVALID);
        CHECK(memcmp(&unchanged, &lookup, sizeof(lookup)) == 0);
        key.backing.key.inode++;
        CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, key) == TB_SYMBOL_REFERENCE_INVALID);
        CHECK(memcmp(&unchanged, &lookup, sizeof(lookup)) == 0);
        key.backing = backing;
        key.record_offset++;
        CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, key) == TB_SYMBOL_REFERENCE_PENDING);
        CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_MISSING_DIE);
        key.unit_offset = 1;
        CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, key) == TB_SYMBOL_REFERENCE_PENDING);
        CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_RANGE);
        key.section_index = 42;
        CHECK(tb_symbol_dwarf_source_record_init(&lookup, sources, key) == TB_SYMBOL_REFERENCE_PENDING);
        CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_DEPENDENCY);
    }
    discard(sources, &cache);

    /* Every count ceiling is enforced before a source inventory can publish. */
    if (!unknown && !duplicate_signature) {
        cache.limit = construction_peak;
        sources = tb_symbol_dwarf_sources_create(request, &cache);
        CHECK(sources && complete(sources) == TB_SYMBOL_SUCCESS);
        discard(sources, &cache);
        cache.limit = construction_peak - 1;
        sources = tb_symbol_dwarf_sources_create(request, &cache);
        CHECK(sources && complete(sources) == TB_SYMBOL_RESOURCE_FAILURE);
        discard(sources, &cache);
        cache.limit = 16 * 1024 * 1024;

        TbSymbolDwarfSourcesRequest_t empty = request;
        empty.count = 0;
        empty.selections = NULL;
        sources = tb_symbol_dwarf_sources_create(empty, &cache);
        CHECK(sources && complete(sources) == TB_SYMBOL_SUCCESS);
        CHECK(tb_symbol_dwarf_sources_coverage(sources, &coverage) && !coverage.units && !coverage.scopes);
        CHECK(tb_symbol_dwarf_source_type_init(&lookup, sources, reference) == TB_SYMBOL_REFERENCE_PENDING);
        CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_MISSING_TYPE);
        discard(sources, &cache);
        for (unsigned limit = 0; limit < 4; ++limit) {
            TbSymbolDwarfSourcesRequest_t bounded = request;
            if (limit == 0)
                --bounded.limits.units;
            if (limit == 1)
                --bounded.limits.abbreviations;
            if (limit == 2)
                --bounded.limits.dies;
            if (limit == 3)
                --bounded.limits.attributes;

            sources = tb_symbol_dwarf_sources_create(bounded, &cache);
            CHECK(sources && complete(sources) == TB_SYMBOL_RESOURCE_FAILURE);
            CHECK(!tb_symbol_dwarf_sources_coverage(sources, &coverage));
            discard(sources, &cache);
        }
        bool reached_success = false;
        for (long allocation = 0; allocation < 150; ++allocation) {
            fail_after = allocation;
            sources = tb_symbol_dwarf_sources_create(request, &cache);
            TbSymbolOutcome_e outcome = sources ? complete(sources) : TB_SYMBOL_RESOURCE_FAILURE;
            fail_after = -1;
            CHECK(outcome == TB_SYMBOL_RESOURCE_FAILURE || outcome == TB_SYMBOL_SUCCESS);
            discard(sources, &cache);
            if (outcome == TB_SYMBOL_SUCCESS) {
                reached_success = true;
                break;
            }
        }
        CHECK(reached_success);
        selections[1].abbrev_section = UINT64_MAX;
        sources = tb_symbol_dwarf_sources_create(request, &cache);
        CHECK(sources && complete(sources) == TB_SYMBOL_SUCCESS);
        CHECK(tb_symbol_dwarf_sources_coverage(sources, &coverage) && coverage.dependent_units == 1);
        CHECK(tb_symbol_dwarf_source_type_init(&lookup, sources, reference) == TB_SYMBOL_REFERENCE_PENDING);
        reference.value = 0x1234;
        CHECK(tb_symbol_dwarf_source_type_init(&lookup, sources, reference) == TB_SYMBOL_REFERENCE_PENDING);
        CHECK(lookup_complete(&lookup) == TB_SYMBOL_REFERENCE_DEPENDENCY);
        discard(sources, &cache);
        selections[1].abbrev_section = 4;

        sources = tb_symbol_dwarf_sources_create(request, &cache);
        read_error = EIO;
        CHECK(sources && complete(sources) == TB_SYMBOL_OPERATIONAL_FAILURE);
        discard(sources, &cache);
        for (uint64_t turns = 0; turns <= construction_turns; ++turns) {
            sources = tb_symbol_dwarf_sources_create(request, &cache);
            CHECK(sources);
            for (uint64_t step = 0; step < turns && !tb_symbol_dwarf_sources_ready(sources); ++step) {
                inspected = 0;
                CHECK(tb_symbol_dwarf_sources_step(sources, 64) == TB_SYMBOL_PENDING ||
                      tb_symbol_dwarf_sources_ready(sources));
            }
            if (!tb_symbol_dwarf_sources_ready(sources))
                CHECK(tb_symbol_dwarf_sources_cancel(sources));
            discard(sources, &cache);
        }
        selections[1].section_index = 1;
        sources = tb_symbol_dwarf_sources_create(request, &cache);
        CHECK(sources && complete(sources) == TB_SYMBOL_MALFORMED);
        discard(sources, &cache);
    }

    observed = NULL;
    tb_symbol_sections_destroy(directory);
    CHECK(directory_budget.used == 0 && close(fd) == 0 && unlink(retained_path) == 0);
}


int main(void)
{
    for (width = 4; width <= 8; width += 4) {
        for (unsigned endian = 0; endian < 2; ++endian) {
            order = endian == 0 ? TB_SYMBOL_LITTLE_ENDIAN : TB_SYMBOL_BIG_ENDIAN;
            run(false, false, 0);
            run(true, false, 0);
            run(false, true, 0);
            run(true, true, 0);
            for (unsigned fault = 1; fault <= 5; ++fault)
                run(false, false, fault);
        }
    }
    return 0;
}
