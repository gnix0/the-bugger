#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_types.h"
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
    TYPE_NORMAL,
    TYPE_ABSENT,
    TYPE_CYCLE,
    TYPE_ARRAY,
    TYPE_NON_TYPE,
    TYPE_BAD_REFERENCE,
    TYPE_MISSING_TARGET,
    TYPE_ANONYMOUS,
    TYPE_UNKNOWN_LANGUAGE,
    TYPE_DUPLICATE,
    TYPE_SIGNATURE,
    TYPE_SIGNATURE_DUPLICATE,
    TYPE_SIGNATURE_MISSING,
    TYPE_ALTERNATIVES,
    TYPE_SUPPLEMENTARY,
    TYPE_SIGNATURE_UNSUPPORTED
} TypeFixture_e;

static unsigned char image[8192];
static unsigned width;
static unsigned version;
static bool little;
static bool dwarf64;
static size_t at;
static uint64_t selected_offset;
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


static size_t unit(unsigned unit_version, bool type_unit)
{
    size_t start = at;
    if (dwarf64) {
        put(at, 4, UINT32_MAX);
        at += 4;
    }
    at += dwarf64 ? 8 : 4;
    put(at, 2, unit_version);
    at += 2;
    if (unit_version == 5) {
        byte(1);
        byte(width);
    }
    put(at, dwarf64 ? 8 : 4, 0);
    at += dwarf64 ? 8 : 4;
    if (unit_version == 4)
        byte(width);
    if (type_unit) {
        put(at, 8, UINT64_C(0x123456789abcdef0));
        at += 8;
        put(at, dwarf64 ? 8 : 4, at - start + (dwarf64 ? 8 : 4) + 3);
        at += dwarf64 ? 8 : 4;
        byte(12);
    } else {
        byte(1);
    }
    put(at, 2, 4);
    at += 2;

    return start;
}


static void end_unit(size_t start)
{
    byte(0);
    put(start + (dwarf64 ? 4 : 0), dwarf64 ? 8 : 4, at - start - (dwarf64 ? 12 : 4));
}


static void fixture(TypeFixture_e variant)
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
    bool signatures = variant == TYPE_SIGNATURE || variant == TYPE_SIGNATURE_DUPLICATE ||
        variant == TYPE_SIGNATURE_UNSUPPORTED;
    put(width == 4 ? 48 : 60, 2, signatures ? 4 : 3);

    at = 1024;
    size_t first = unit(version, false);
    selected_offset = at - first;
    unsigned code = variant == TYPE_ABSENT ? 5 : variant == TYPE_ARRAY ? 6 :
        variant == TYPE_NON_TYPE ? 7 : variant == TYPE_BAD_REFERENCE ? 8 :
        variant == TYPE_SIGNATURE || variant == TYPE_SIGNATURE_DUPLICATE ||
        variant == TYPE_SIGNATURE_MISSING || variant == TYPE_SIGNATURE_UNSUPPORTED ? 13 :
        variant == TYPE_ALTERNATIVES ? 14 :
        variant == TYPE_SUPPLEMENTARY ? 16 : 2;
    byte(code);
    size_t reference = at;
    if (code == 2 || code == 8 || code == 16)
        at += code == 8 || code == 16 ? 4 : dwarf64 ? 8 : 4;
    if (code == 14)
        at += 2 * (dwarf64 ? 8 : 4);
    if (code == 13) {
        put(at, 8, UINT64_C(0x123456789abcdef0));
        at += 8;
    }
    end_unit(first);
    size_t second = unit(version, false);
    if (variant == TYPE_UNKNOWN_LANGUAGE)
        put(at - 2, 2, UINT16_MAX);
    size_t qualifier = at - first;
    byte(variant == TYPE_DUPLICATE ? 11 : 3);
    size_t leaf_reference = at;
    at += 4;
    if (variant == TYPE_DUPLICATE)
        at += 4;
    size_t leaf = at - second;
    byte(variant == TYPE_ANONYMOUS ? 9 : 4);
    if (variant != TYPE_ANONYMOUS) {
        memcpy(image + at, "int", 4);
        at += 4;
    }
    put(leaf_reference, 4, leaf);
    if (variant == TYPE_DUPLICATE)
        put(leaf_reference + 4, 4, leaf);
    if (variant == TYPE_ALTERNATIVES) {
        size_t owner = at - first;
        byte(15);
        put(at, 4, leaf);
        at += 4;
        size_t other_owner = at - first;
        byte(15);
        put(at, 4, at - second + 4);
        at += 4;
        byte(4);
        memcpy(image + at, "int", 4);
        at += 4;
        put(reference, dwarf64 ? 8 : 4, owner);
        put(reference + (dwarf64 ? 8 : 4), dwarf64 ? 8 : 4, other_owner);
    }
    end_unit(second);
    if (code == 2 || code == 8)
        put(reference, code == 8 ? 4 : dwarf64 ? 8 : 4,
            variant == TYPE_CYCLE ? selected_offset :
                variant == TYPE_MISSING_TARGET ? qualifier + 1 : qualifier);
    section(1, first, at - first);

    if (signatures) {
        at = 2048;
        size_t begin = at;
        unsigned count = variant == TYPE_SIGNATURE_DUPLICATE ? 2 : 1;
        for (unsigned i = 0; i < count; ++i) {
            size_t start = unit(4, true);
            byte(4);
            memcpy(image + at, "int", 4);
            at += 4;
            end_unit(start);
        }
        section(3, begin, at - begin);
    }
    at = 4096;
    schema(1, 0x11, true);
    attribute(0x13, TB_SYMBOL_FORM_DATA2);
    attribute(0, 0);
    schema(2, 0x0f, false);
    attribute(0x49, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0, 0);
    schema(3, 0x26, false);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(4, 0x24, false);
    attribute(0x03, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    schema(5, 0x0f, false);
    attribute(0, 0);
    schema(6, 0x01, false);
    attribute(0, 0);
    schema(7, 0x34, false);
    attribute(0, 0);
    schema(8, 0x0f, false);
    attribute(0x49, TB_SYMBOL_FORM_DATA4);
    attribute(0, 0);
    schema(9, 0x24, false);
    attribute(0, 0);
    schema(11, 0x26, false);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(12, 0x41, true);
    attribute(0x13, TB_SYMBOL_FORM_DATA2);
    attribute(0, 0);
    schema(13, 0x0f, false);
    attribute(0x49, TB_SYMBOL_FORM_REF_SIG8);
    attribute(0, 0);
    schema(14, 0x0f, false);
    attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0x31, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0, 0);
    schema(15, 0x0f, false);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    if (variant == TYPE_SUPPLEMENTARY || variant == TYPE_SIGNATURE_UNSUPPORTED) {
        schema(16, 0x0f, false);
        attribute(0x49, TB_SYMBOL_FORM_REF_SUP4);
        attribute(0, 0);
    }
    byte(0);
    section(2, 4096, at - 4096);
}


static TbSymbolDwarfTypeStatus_e drive(TbSymbolDwarfType_t *type, unsigned *turns)
{
    TbSymbolDwarfTypeStatus_e status = TB_SYMBOL_DWARF_TYPE_PENDING;
    *turns = 0;
    while (status == TB_SYMBOL_DWARF_TYPE_PENDING) {
        CHECK(++*turns < 1000000);
        TbSymbolDwarfTypeView_t view;
        CHECK(!tb_symbol_dwarf_type_view(type, &view));
        inspected = 0;
        status = tb_symbol_dwarf_type_step(type, 257);
        CHECK(inspected <= 257);
    }
    return status;
}


static void retire(TbSymbolDwarfType_t *type, TbSymbolBudget_t *budget)
{
    unsigned calls = 0;
    CHECK(!tb_symbol_dwarf_type_discard(type));
    TbSymbolDwarfTypeView_t view;
    CHECK(!tb_symbol_dwarf_type_view(type, &view));
    while (!tb_symbol_dwarf_type_discard(type))
        CHECK(++calls < 100000);
    CHECK(budget->used == 0);
}


static TbSymbolDwarfReferencesStatus_e drive_references(TbSymbolDwarfReferences_t *references,
    unsigned *turns)
{
    TbSymbolDwarfReferencesStatus_e status = TB_SYMBOL_DWARF_REFERENCES_PENDING;
    *turns = 0;
    while (status == TB_SYMBOL_DWARF_REFERENCES_PENDING) {
        CHECK(++*turns < 100000);
        TbSymbolInheritedReferenceView_t view;
        CHECK(!tb_symbol_dwarf_references_view(references, &view));
        inspected = 0;
        status = tb_symbol_dwarf_references_step(references, 17);
        CHECK(inspected == 0);
    }
    return status;
}


static void reference_checks(TbSymbolDwarfTypeRequest_t type_request)
{
    TbSymbolDwarfReferencesRequest_t request = {
        .sources           = type_request.names.sources,
        .semantics         = type_request.names.semantics,
        .associations      = type_request.associations,
        .association_count = type_request.association_count,
        .field             = TB_SYMBOL_INHERIT_TYPE
    };
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 1024 * 1024));
    TbSymbolDwarfReferences_t *references = tb_symbol_dwarf_references_create(request, &budget);
    CHECK(references);
    unsigned turns;
    CHECK(drive_references(references, &turns) == TB_SYMBOL_DWARF_REFERENCES_FOUND);
    TbSymbolInheritedReferenceView_t view;
    CHECK(tb_symbol_dwarf_references_view(references, &view) && view.count == 1);
    CHECK(view.facts[0].reference.kind == TB_SYMBOL_REFERENCE_INFO);
    CHECK(view.facts[0].target.unit_offset != view.selected.unit_offset);
    tb_symbol_dwarf_references_destroy(references);
    CHECK(budget.used == 0);
    for (unsigned cancel = 0; cancel < turns; ++cancel) {
        references = tb_symbol_dwarf_references_create(request, &budget);
        CHECK(references);
        for (unsigned step = 0; step < cancel; ++step)
            CHECK(tb_symbol_dwarf_references_step(references, 17) == TB_SYMBOL_DWARF_REFERENCES_PENDING);
        uint64_t progress = tb_symbol_dwarf_references_progress(references);
        CHECK(tb_symbol_dwarf_references_step(references, 0) == TB_SYMBOL_DWARF_REFERENCES_INVALID);
        CHECK(tb_symbol_dwarf_references_step(references, 257) == TB_SYMBOL_DWARF_REFERENCES_INVALID);
        CHECK(tb_symbol_dwarf_references_progress(references) == progress);
        CHECK(tb_symbol_dwarf_references_cancel(references));
        CHECK(tb_symbol_dwarf_references_step(references, 17) == TB_SYMBOL_DWARF_REFERENCES_CANCELLED);
        CHECK(!tb_symbol_dwarf_references_view(references, &view));
        tb_symbol_dwarf_references_destroy(references);
        CHECK(budget.used == 0);
    }
    for (long allocation = 0; allocation < 4; ++allocation) {
        fail_after = allocation;
        references = tb_symbol_dwarf_references_create(request, &budget);
        if (references) {
            unsigned steps;
            CHECK(drive_references(references, &steps) == (allocation == 3 ?
                TB_SYMBOL_DWARF_REFERENCES_FOUND : TB_SYMBOL_DWARF_REFERENCES_RESOURCE));
            tb_symbol_dwarf_references_destroy(references);
        } else {
            CHECK(allocation == 0);
        }
        fail_after = -1;
        CHECK(budget.used == 0);
    }
    request.field = TB_SYMBOL_INHERIT_OBJECT_POINTER;
    references = tb_symbol_dwarf_references_create(request, &budget);
    CHECK(references);
    unsigned steps;
    CHECK(drive_references(references, &steps) == TB_SYMBOL_DWARF_REFERENCES_ABSENT);
    CHECK(tb_symbol_dwarf_references_view(references, &view) && !view.count && view.slots);
    tb_symbol_dwarf_references_destroy(references);
    CHECK(budget.used == 0);
    request.field = TB_SYMBOL_INHERIT_NAME;
    CHECK(!tb_symbol_dwarf_references_create(request, &budget) && budget.used == 0);
    printf("reference faults: %u cancellation points\n", turns);
}


static void fault_checks(TbSymbolDwarfTypeRequest_t request)
{
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 16 * 1024 * 1024));
    measured = &budget;
    peak = 0;
    TbSymbolDwarfType_t *type = tb_symbol_dwarf_type_create(request, &budget);
    CHECK(type);
    unsigned turns;
    CHECK(drive(type, &turns) == TB_SYMBOL_DWARF_TYPE_READY);
    size_t required = peak;
    measured = NULL;
    retire(type, &budget);
    for (size_t limit = required - 1; limit <= required; ++limit) {
        CHECK(tb_symbol_budget_init(&budget, limit));
        type = tb_symbol_dwarf_type_create(request, &budget);
        CHECK(type);
        unsigned steps;
        CHECK(drive(type, &steps) == (limit == required ? TB_SYMBOL_DWARF_TYPE_READY :
            TB_SYMBOL_DWARF_TYPE_RESOURCE));
        retire(type, &budget);
    }
    TbSymbolBudget_t parent;
    CHECK(tb_symbol_budget_init(&parent, required - 1));
    CHECK(tb_symbol_budget_init_child(&budget, required, &parent));
    type = tb_symbol_dwarf_type_create(request, &budget);
    CHECK(type);
    unsigned steps;
    CHECK(drive(type, &steps) == TB_SYMBOL_DWARF_TYPE_RESOURCE);
    retire(type, &budget);
    CHECK(parent.used == 0);
    CHECK(tb_symbol_budget_init(&budget, 16 * 1024 * 1024));
    bool success = false;
    for (long allocation = 0; allocation < 1000 && !success; ++allocation) {
        fail_after = allocation;
        type = tb_symbol_dwarf_type_create(request, &budget);
        if (type) {
            TbSymbolDwarfTypeStatus_e status = drive(type, &steps);
            success = status == TB_SYMBOL_DWARF_TYPE_READY;
            CHECK(success || status == TB_SYMBOL_DWARF_TYPE_RESOURCE);
            TbSymbolDwarfTypeView_t view;
            CHECK(tb_symbol_dwarf_type_view(type, &view) == success);
            retire(type, &budget);
        }
        CHECK(budget.used == 0);
        fail_after = -1;
    }
    CHECK(success);
    for (unsigned cancel = 0; cancel < turns; ++cancel) {
        type = tb_symbol_dwarf_type_create(request, &budget);
        CHECK(type);
        for (unsigned step = 0; step < cancel; ++step)
            CHECK(tb_symbol_dwarf_type_step(type, 257) == TB_SYMBOL_DWARF_TYPE_PENDING);
        uint64_t progress = tb_symbol_dwarf_type_progress(type);
        CHECK(tb_symbol_dwarf_type_step(type, 63) == TB_SYMBOL_DWARF_TYPE_INVALID);
        CHECK(tb_symbol_dwarf_type_step(type, 65537) == TB_SYMBOL_DWARF_TYPE_INVALID);
        CHECK(tb_symbol_dwarf_type_progress(type) == progress && tb_symbol_dwarf_type_cancel(type));
        CHECK(tb_symbol_dwarf_type_step(type, 257) == TB_SYMBOL_DWARF_TYPE_CANCELLED);
        retire(type, &budget);
    }
    type = tb_symbol_dwarf_type_create(request, &budget);
    CHECK(type);
    blocked = true;
    unsigned unchanged = 0;
    for (unsigned step = 0; step < 10000 && unchanged < 10; ++step) {
        uint64_t progress = tb_symbol_dwarf_type_progress(type);
        CHECK(tb_symbol_dwarf_type_step(type, 257) == TB_SYMBOL_DWARF_TYPE_PENDING);
        unchanged = progress == tb_symbol_dwarf_type_progress(type) ? unchanged + 1 : 0;
    }
    CHECK(unchanged == 10);
    blocked = false;
    CHECK(drive(type, &steps) == TB_SYMBOL_DWARF_TYPE_READY);
    retire(type, &budget);
    type = tb_symbol_dwarf_type_create(request, &budget);
    CHECK(type);
    read_error = true;
    CHECK(drive(type, &steps) == TB_SYMBOL_DWARF_TYPE_OPERATIONAL);
    read_error = false;
    retire(type, &budget);
    TbSymbolDwarfTypeRequest_t limited = request;
    limited.nodes = 2;
    type = tb_symbol_dwarf_type_create(limited, &budget);
    CHECK(type && drive(type, &steps) == TB_SYMBOL_DWARF_TYPE_RESOURCE);
    retire(type, &budget);
    limited = request;
    limited.names.text_bytes = 2;
    type = tb_symbol_dwarf_type_create(limited, &budget);
    CHECK(type && drive(type, &steps) == TB_SYMBOL_DWARF_TYPE_RESOURCE);
    retire(type, &budget);
    limited = request;
    limited.association_count = 0;
    type = tb_symbol_dwarf_type_create(limited, &budget);
    CHECK(type && drive(type, &steps) == TB_SYMBOL_DWARF_TYPE_DEPENDENCY);
    retire(type, &budget);
    limited = request;
    limited.nodes = 0;
    CHECK(!tb_symbol_dwarf_type_create(limited, &budget) && budget.used == 0);
    limited = request;
    limited.names.directory.entries = NULL;
    CHECK(!tb_symbol_dwarf_type_create(limited, &budget) && budget.used == 0);
    printf("type faults: %u cancellation points; peak %zu bytes\n", turns, required);
}


static void run(TypeFixture_e variant)
{
    fixture(variant);
    char temporary[] = "/tmp/tb-dwarf-types-XXXXXX";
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
    CHECK(tb_symbol_budget_init(&budget, 16 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&construction, 16 * 1024 * 1024));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, descriptor, &budget);
    CHECK(directory);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_sections_step(directory, 64);
    TbSymbolSectionsView_t view;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(directory, &view));
    TbSymbolDwarfSourceSelection_t selections[] = {
        {
            .section_index  = 1,
            .abbrev_section = 2,
            .kind           = TB_SYMBOL_DWARF_INFO
        },
        {
            .section_index  = 3,
            .abbrev_section = 2,
            .kind           = TB_SYMBOL_DWARF_TYPES
        }
    };
    bool signature = variant == TYPE_SIGNATURE || variant == TYPE_SIGNATURE_DUPLICATE ||
        variant == TYPE_SIGNATURE_UNSUPPORTED;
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
        .selections = selections,
        .count      = signature ? 2 : 1,
        .descriptor = descriptor,
        .limits = {
            .scopes        = 2,
            .units         = 8,
            .abbreviations = 4,
            .dies          = 30,
            .attributes    = 40
        }
    };
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(source_request, &budget);
    CHECK(sources);
    outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_dwarf_sources_step(sources, 64);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolDwarfInfoAssociation_t associations[] = {
        {
            .source_scope = 0,
            .info_scope   = 0
        },
        {
            .source_scope = 1,
            .info_scope   = 0
        }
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
        .associations      = associations,
        .association_count = signature ? 2 : 1,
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
    TbSymbolDwarfTypeRequest_t request = {
        .names = {
            .sources             = sources,
            .semantics           = semantics,
            .directory           = view,
            .string_section      = UINT64_MAX,
            .line_string_section = UINT64_MAX,
            .offset_section      = UINT64_MAX,
            .descriptor          = descriptor,
            .text_bytes          = 1024
        },
        .associations      = associations,
        .association_count = semantic_request.association_count,
        .limits            = semantic_request.limits,
        .nodes             = 16
    };
    TbSymbolDwarfType_t *type = tb_symbol_dwarf_type_create(request, &construction);
    CHECK(type);
    unsigned turns;
    TbSymbolDwarfTypeStatus_e status = drive(type, &turns);
    TbSymbolDwarfTypeStatus_e expected = variant == TYPE_NORMAL || variant == TYPE_SIGNATURE ?
        TB_SYMBOL_DWARF_TYPE_READY :
        variant == TYPE_ABSENT || variant == TYPE_ARRAY || variant == TYPE_ALTERNATIVES ?
        TB_SYMBOL_DWARF_TYPE_PARTIAL : variant == TYPE_CYCLE || variant == TYPE_DUPLICATE ||
        variant == TYPE_SIGNATURE_DUPLICATE ? TB_SYMBOL_DWARF_TYPE_CONFLICT :
        variant == TYPE_ANONYMOUS || variant == TYPE_UNKNOWN_LANGUAGE || variant == TYPE_SUPPLEMENTARY ||
        variant == TYPE_SIGNATURE_UNSUPPORTED ?
        TB_SYMBOL_DWARF_TYPE_UNSUPPORTED :
        variant == TYPE_SIGNATURE_MISSING ? TB_SYMBOL_DWARF_TYPE_DEPENDENCY : TB_SYMBOL_DWARF_TYPE_MALFORMED;
    if (status != expected) {
        TbSymbolDwarfTypeFailure_t failure = tb_symbol_dwarf_type_failure(type);
        fprintf(stderr, "variant=%u width=%u version=%u dwarf64=%u status=%u expected=%u stage=%u ref=%u\n",
            (unsigned)variant, width, version, dwarf64, (unsigned)status, (unsigned)expected,
            (unsigned)failure.stage, (unsigned)failure.references.reference_status);
    }
    CHECK(status == expected);
    TbSymbolDwarfTypeView_t result;
    if (status == TB_SYMBOL_DWARF_TYPE_READY) {
        CHECK(tb_symbol_dwarf_type_view(type, &result));
        CHECK(result.recipe.complete && result.recipe.count == (signature ? 2 : 3));
        CHECK(result.leaf_available && result.leaf.qualified.available &&
            result.leaf.qualified.text.bytes == 3);
        CHECK(memcmp(result.leaf.qualified.text.data, "int", 3) == 0);
        if (signature) {
            CHECK(result.recipe.nodes[1].record.section_index == 3);
            CHECK(result.recipe.nodes[0].references.facts[0].reference.kind == TB_SYMBOL_REFERENCE_SIGNATURE);
        } else {
            CHECK(result.recipe.nodes[0].kind == TB_SYMBOL_TYPE_POINTER);
            CHECK(result.recipe.nodes[1].kind == TB_SYMBOL_TYPE_CONST);
            CHECK(result.recipe.nodes[2].kind == TB_SYMBOL_TYPE_BASE);
            CHECK(result.recipe.nodes[1].record.unit_offset != result.recipe.selected.unit_offset);
        }
    } else if (status == TB_SYMBOL_DWARF_TYPE_PARTIAL) {
        CHECK(tb_symbol_dwarf_type_view(type, &result) && !result.recipe.complete && !result.leaf_available);
        CHECK(result.recipe.partial == (variant == TYPE_ABSENT ? TB_SYMBOL_TYPE_MISSING_TYPE :
            variant == TYPE_ARRAY ? TB_SYMBOL_TYPE_UNSUPPORTED_CONSTRUCTOR :
                TB_SYMBOL_TYPE_ALTERNATIVE_TARGETS));
        if (variant == TYPE_ALTERNATIVES) {
            CHECK(result.recipe.nodes[0].references.count == 2);
            CHECK(result.recipe.nodes[0].references.facts[0].target.record_offset !=
                result.recipe.nodes[0].references.facts[1].target.record_offset);
        }
    } else {
        CHECK(!tb_symbol_dwarf_type_view(type, &result));
    }
    retire(type, &construction);
    if (variant == TYPE_NORMAL && width == 8 && version == 5 && little && !dwarf64) {
        reference_checks(request);
        fault_checks(request);
    }
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_semantics_discard(semantics))
        CHECK(++cleanup < 100000);
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 200000);
    tb_symbol_sections_destroy(directory);
    CHECK(budget.used == 0 && close(descriptor) == 0 && unlink(temporary) == 0);
}


int main(void)
{
    for (width = 4; width <= 8; width += 4) {
        for (version = 4; version <= 5; ++version) {
            for (unsigned endian = 0; endian < 2; ++endian) {
                little = endian == 0;
                for (unsigned format = 0; format < 2; ++format) {
                    dwarf64 = format != 0;
                    for (TypeFixture_e variant = TYPE_NORMAL;
                         variant <= TYPE_SIGNATURE_UNSUPPORTED; ++variant) {
                        if ((variant != TYPE_SUPPLEMENTARY && variant != TYPE_SIGNATURE_UNSUPPORTED) ||
                            version == 5)
                            run(variant);
                    }
                }
            }
        }
    }
    return 0;
}
