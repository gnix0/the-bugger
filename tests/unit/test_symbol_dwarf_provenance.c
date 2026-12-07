#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_provenance.h"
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


static TbSymbolDwarfProvenanceStatus_e drive(TbSymbolDwarfProvenance_t *source, unsigned *turns)
{
    TbSymbolDwarfProvenanceStatus_e status = TB_SYMBOL_PROVENANCE_PENDING;
    *turns = 0;
    while (status == TB_SYMBOL_PROVENANCE_PENDING) {
        CHECK(++*turns < 1000000);
        TbSymbolDwarfProvenanceView_t view;
        CHECK(!tb_symbol_dwarf_provenance_view(source, &view));
        inspected = 0;
        status = tb_symbol_dwarf_provenance_step(source, *turns % 2 ? 257 : 64);
        CHECK(inspected <= 257);
    }
    return status;
}


static void retire(TbSymbolDwarfProvenance_t *source, TbSymbolBudget_t *budget)
{
    unsigned turns = 0;
    while (!tb_symbol_dwarf_provenance_discard(source)) {
        TbSymbolDwarfProvenanceView_t view;
        CHECK(!tb_symbol_dwarf_provenance_view(source, &view));
        CHECK(++turns < 100000);
    }
    CHECK(budget->used == 0);
}


static void faults(TbSymbolDwarfProvenanceRequest_t request)
{
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    measured = &budget;
    peak = 0;
    TbSymbolDwarfProvenance_t *source = tb_symbol_dwarf_provenance_create(request, &budget);
    CHECK(source);
    unsigned turns;
    CHECK(drive(source, &turns) == TB_SYMBOL_PROVENANCE_READY);
    size_t required = peak;
    measured = NULL;
    retire(source, &budget);
    for (size_t limit = required - 1; limit <= required; ++limit) {
        CHECK(tb_symbol_budget_init(&budget, limit));
        source = tb_symbol_dwarf_provenance_create(request, &budget);
        CHECK(source);
        CHECK(drive(source, &turns) == (limit == required ? TB_SYMBOL_PROVENANCE_READY :
            TB_SYMBOL_PROVENANCE_RESOURCE));
        retire(source, &budget);
    }
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    bool complete = false;
    for (long fail = 0; fail < 1000 && !complete; ++fail) {
        fail_after = fail;
        source = tb_symbol_dwarf_provenance_create(request, &budget);
        if (source) {
            TbSymbolDwarfProvenanceStatus_e status = drive(source, &turns);
            complete = status == TB_SYMBOL_PROVENANCE_READY;
            CHECK(complete || status == TB_SYMBOL_PROVENANCE_RESOURCE);
            retire(source, &budget);
        }
        fail_after = -1;
        CHECK(budget.used == 0);
    }
    CHECK(complete);
    unsigned cancellation_points = turns;
    for (unsigned cut = 0; cut < cancellation_points; ++cut) {
        source = tb_symbol_dwarf_provenance_create(request, &budget);
        CHECK(source);
        for (unsigned i = 0; i < cut; ++i)
            CHECK(tb_symbol_dwarf_provenance_step(source, i % 2 ? 64 : 257) == TB_SYMBOL_PROVENANCE_PENDING);
        CHECK(tb_symbol_dwarf_provenance_cancel(source));
        CHECK(tb_symbol_dwarf_provenance_step(source, 257) == TB_SYMBOL_PROVENANCE_CANCELLED);
        retire(source, &budget);
    }
    source = tb_symbol_dwarf_provenance_create(request, &budget);
    CHECK(source);
    blocked = true;
    uint64_t before = UINT64_MAX;
    bool stalled = false;
    for (unsigned i = 0; i < 10000; ++i) {
        CHECK(tb_symbol_dwarf_provenance_step(source, 257) == TB_SYMBOL_PROVENANCE_PENDING);
        uint64_t progress = tb_symbol_dwarf_provenance_progress(source);
        if (progress == before) {
            stalled = true;
            break;
        }
        before = progress;
    }
    CHECK(stalled);
    for (unsigned i = 0; i < 10; ++i) {
        CHECK(tb_symbol_dwarf_provenance_step(source, 257) == TB_SYMBOL_PROVENANCE_PENDING);
        CHECK(tb_symbol_dwarf_provenance_progress(source) == before);
    }
    blocked = false;
    CHECK(drive(source, &turns) == TB_SYMBOL_PROVENANCE_READY);
    retire(source, &budget);
    source = tb_symbol_dwarf_provenance_create(request, &budget);
    CHECK(source);
    read_error = true;
    CHECK(drive(source, &turns) == TB_SYMBOL_PROVENANCE_OPERATIONAL);
    read_error = false;
    retire(source, &budget);
    TbSymbolBudget_t parent;
    CHECK(tb_symbol_budget_init(&parent, required - 1));
    CHECK(tb_symbol_budget_init_child(&budget, required, &parent));
    source = tb_symbol_dwarf_provenance_create(request, &budget);
    CHECK(source && drive(source, &turns) == TB_SYMBOL_PROVENANCE_RESOURCE);
    retire(source, &budget);
    CHECK(parent.used == 0 && tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    for (unsigned boundary = 0; boundary < 6; ++boundary) {
        TbSymbolDwarfProvenanceRequest_t limited = request;
        if (boundary == 0)
            limited.path_bytes = 15;
        else if (boundary == 1)
            limited.metadata.text_bytes = 1;
        else if (boundary == 2)
            limited.line_entries = 1;
        else if (boundary == 3)
            limited.line_fields = 1;
        else if (boundary == 4)
            limited.line_rows = 1;
        else
            limited.line_section = UINT64_MAX;
        source = tb_symbol_dwarf_provenance_create(limited, &budget);
        CHECK(source);
        TbSymbolDwarfProvenanceStatus_e status = drive(source, &turns);
        CHECK(status == (boundary == 5 ? TB_SYMBOL_PROVENANCE_PARTIAL : TB_SYMBOL_PROVENANCE_RESOURCE));
        retire(source, &budget);
    }
    request.path_bytes = 16;
    source = tb_symbol_dwarf_provenance_create(request, &budget);
    CHECK(source && drive(source, &turns) == TB_SYMBOL_PROVENANCE_READY);
    uint64_t progress = tb_symbol_dwarf_provenance_progress(source);
    CHECK(tb_symbol_dwarf_provenance_step(source, 0) == TB_SYMBOL_PROVENANCE_INVALID);
    CHECK(tb_symbol_dwarf_provenance_step(source, 65537) == TB_SYMBOL_PROVENANCE_INVALID);
    CHECK(tb_symbol_dwarf_provenance_progress(source) == progress);
    retire(source, &budget);
    printf("fault checks: required=%zu bytes cancellation_points=%u\n", required, cancellation_points);
}


static void run(SourceFixture_e variant)
{
    fixture(variant);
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
            .record_offset = selected_offset,
            .entry_index   = UINT64_MAX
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
    TbSymbolDwarfSemantics_t *semantics = tb_symbol_dwarf_semantics_create(semantic_request, &budget);
    CHECK(semantics);
    TbSymbolDwarfSemanticStatus_e semantic_status = TB_SYMBOL_SEMANTIC_PENDING;
    while (semantic_status == TB_SYMBOL_SEMANTIC_PENDING)
        semantic_status = tb_symbol_dwarf_semantics_step(semantics, 17);
    CHECK(semantic_status == TB_SYMBOL_SEMANTIC_READY);
    TbSymbolDwarfProvenanceRequest_t request = {
        .metadata = {
            .sources             = sources,
            .semantics           = semantics,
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
    };
    TbSymbolDwarfProvenance_t *source = tb_symbol_dwarf_provenance_create(request, &construction);
    CHECK(source);
    unsigned turns;
    TbSymbolDwarfProvenanceStatus_e status = drive(source, &turns);
    TbSymbolDwarfProvenanceStatus_e expected = variant == SOURCE_NO_FILE ? TB_SYMBOL_PROVENANCE_ABSENT :
        variant == SOURCE_DUPLICATE_FILE ? TB_SYMBOL_PROVENANCE_CONFLICT :
        variant == SOURCE_BAD_FILE || variant == SOURCE_MALFORMED_LINE || variant == SOURCE_INTERIOR_LINE ||
        variant == SOURCE_BAD_PATH || (variant == SOURCE_EMPTY_PATH && line_version < 5) ?
        TB_SYMBOL_PROVENANCE_MALFORMED :
        variant == SOURCE_ZERO_FILE || variant == SOURCE_NO_LINE || variant == SOURCE_MIXED_UNIT ||
        variant == SOURCE_MULTIPLE_OWNERS || variant == SOURCE_UNSUPPORTED_LINE ||
        variant == SOURCE_EMPTY_PATH ||
        (variant == SOURCE_NO_DIRECTORY && line_version < 5) ||
        (variant == SOURCE_CONTEXT_CONFLICT && line_version == 5) ?
        TB_SYMBOL_PROVENANCE_PARTIAL : TB_SYMBOL_PROVENANCE_READY;
    if (status != expected) {
        TbSymbolDwarfProvenanceFailure_t failure = tb_symbol_dwarf_provenance_failure(source);
        fprintf(stderr, "variant=%u width=%u version=%u line=%u dwarf64=%u status=%u expected=%u stage=%u\n",
            (unsigned)variant, width, version, line_version, dwarf64, (unsigned)status, (unsigned)expected,
            (unsigned)failure.stage);
    }
    CHECK(status == expected);
    TbSymbolDwarfProvenanceView_t result;
    if (status == TB_SYMBOL_PROVENANCE_READY || status == TB_SYMBOL_PROVENANCE_PARTIAL ||
        status == TB_SYMBOL_PROVENANCE_ABSENT) {
        CHECK(tb_symbol_dwarf_provenance_view(source, &result));
        CHECK(result.selected.record_offset == selected_offset);
        CHECK(result.candidates == (variant == SOURCE_NO_FILE ? 0U :
            variant == SOURCE_MULTIPLE_OWNERS ? 2U : 1U));
        if (variant == SOURCE_MULTIPLE_OWNERS) {
            TbSymbolDwarfProvenanceCandidate_t other;
            CHECK(tb_symbol_dwarf_provenance_candidate(source, 1, &other));
            CHECK(other.owner.unit_offset == owner_unit && other.owner.record_offset == owner_record + 4);
            CHECK(other.context_available && other.coordinate_status == TB_SYMBOL_SOURCE_PREPARE_AMBIGUOUS);
        }
        if (result.candidates) {
            TbSymbolDwarfProvenanceCandidate_t candidate;
            CHECK(tb_symbol_dwarf_provenance_candidate(source, 0, &candidate));
            CHECK(candidate.owner.unit_offset == owner_unit && candidate.owner.record_offset == owner_record);
            if (variant == SOURCE_UNSUPPORTED_LINE) {
                CHECK(candidate.status == TB_SYMBOL_PROVENANCE_UNSUPPORTED && !candidate.context_available);
            } else if (variant == SOURCE_EMPTY_PATH) {
                CHECK(candidate.status == TB_SYMBOL_PROVENANCE_DEPENDENCY && candidate.file_available &&
                    !candidate.context_available);
            } else if (variant != SOURCE_ZERO_FILE) {
                CHECK(candidate.file_available && candidate.context_available);
                CHECK(candidate.file.file_index == (variant == SOURCE_DYNAMIC_FILE ? 2U : 1U) &&
                    candidate.file.line_version == line_version);
                if (variant == SOURCE_MIXED_UNIT || variant == SOURCE_MULTIPLE_OWNERS)
                    CHECK(candidate.coordinate_status == TB_SYMBOL_SOURCE_PREPARE_AMBIGUOUS);
                else if (variant != SOURCE_NO_LINE) {
                    CHECK(candidate.coordinate_status == TB_SYMBOL_SOURCE_PREPARE_READY);
                    CHECK(candidate.coordinates.line.value == 42 && candidate.coordinates.column.value == 7);
                }
                TbSymbolSourcePathView_t path = candidate.context.candidates[0].path;
                const char *expected_path = variant == SOURCE_DYNAMIC_FILE ? "/compile/dynamic.c" :
                    variant == SOURCE_RELATIVE ? "/image/relative/file.c" :
                    variant == SOURCE_CROSS_UNIT || variant == SOURCE_MIXED_UNIT ||
                    variant == SOURCE_MULTIPLE_OWNERS ? "/other/file.c" :
                    variant == SOURCE_NO_DIRECTORY && line_version < 5 ? "file.c" :
                    variant == SOURCE_CONTEXT_CONFLICT && line_version == 5 ? "/different/file.c" :
                    "/compile/file.c";
                if (variant == SOURCE_LONG_PATH) {
                    CHECK(path.recorded_bytes == 70009);
                    CHECK(memcmp(path.recorded, "/compile/", 9) == 0 && path.recorded[70008] == 'x');
                } else {
                    CHECK(path.recorded_bytes == strlen(expected_path));
                    CHECK(memcmp(path.recorded, expected_path, path.recorded_bytes) == 0);
                }
                if (variant == SOURCE_CONTEXT_CONFLICT && line_version == 5)
                    CHECK(candidate.context.count == 2 && candidate.context.selected == SIZE_MAX);
            }
        }
    } else {
        CHECK(!tb_symbol_dwarf_provenance_view(source, &result));
    }
    retire(source, &construction);
    if ((variant == SOURCE_NORMAL || variant == SOURCE_MANY_ROWS) && width == 8 && little &&
        !dwarf64 && version == 5 && line_version == 5)
        faults(request);
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_semantics_discard(semantics))
        CHECK(++cleanup < 100000);
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 200000);
    tb_symbol_sections_destroy(directory);
    CHECK(budget.used == 0 && construction.used == 0 && close(descriptor) == 0 && unlink(temporary) == 0);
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
                            run(variant);
                            ++cases;
                        }
                    }
                }
            }
        }
    }
    printf("source provenance: %zu encoded cases passed\n", cases);
    return 0;
}
