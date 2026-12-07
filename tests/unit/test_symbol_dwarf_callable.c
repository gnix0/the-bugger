#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_callable.h"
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
    CALL_NORMAL,
    CALL_EMPTY,
    CALL_VARIADIC,
    CALL_ABSENT_RETURN,
    CALL_MISSING_PARAM,
    CALL_ARRAY_PARAM,
    CALL_C_UNPROTOTYPED,
    CALL_C_PROTOTYPED,
    CALL_ARTIFICIAL,
    CALL_METHOD,
    CALL_METHOD_LVALUE,
    CALL_METHOD_POINTER_CONST,
    CALL_REF_CONFLICT,
    CALL_DUPLICATE_TYPE,
    CALL_BAD_FLAG,
    CALL_UNKNOWN_LANGUAGE,
    CALL_LONG_NAME,
    CALL_BINARY_NAME,
    CALL_IMPLICIT_LANGUAGE,
    CALL_UNNAMED
} CallableFixture_e;

static unsigned char image[196608];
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


static void fixture(CallableFixture_e variant)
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
    bool method = variant == CALL_METHOD || variant == CALL_METHOD_LVALUE ||
        variant == CALL_METHOD_POINTER_CONST || variant == CALL_REF_CONFLICT;

    at = 1024;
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
    byte(1);
    if (variant != CALL_IMPLICIT_LANGUAGE) {
        put(at, 2, variant == CALL_UNKNOWN_LANGUAGE ? UINT16_MAX :
            variant == CALL_C_PROTOTYPED || variant == CALL_C_UNPROTOTYPED ? 2 : 4);
        at += 2;
    }
    size_t class_record = at - start;
    if (method) {
        byte(10);
        memcpy(image + at, "Device", 7);
        at += 7;
    }
    selected_offset = at - start;
    byte(2);
    if (variant == CALL_LONG_NAME) {
        memset(image + at, 'f', 70000);
        at += 70000;
        byte(0);
    } else {
        if (variant != CALL_UNNAMED)
            byte('f');
        if (variant == CALL_BINARY_NAME)
            byte(0xff);
        byte(0);
    }
    size_t result_reference = at;
    if (variant != CALL_ABSENT_RETURN)
        at += 4;
    size_t object_reference = at;
    if (method)
        at += 4;
    if (variant == CALL_BAD_FLAG)
        byte(2);
    size_t object_type = 0;
    if (method) {
        put(object_reference, 4, at - start);
        byte(4);
        object_type = at;
        at += 4;
    }
    size_t explicit_reference = 0;
    if (variant != CALL_EMPTY) {
        byte(variant == CALL_ARTIFICIAL ? 4 : 3);
        if (variant != CALL_MISSING_PARAM) {
            explicit_reference = at;
            at += 4;
            if (variant == CALL_DUPLICATE_TYPE)
                at += 4;
        }
    }
    if (variant == CALL_VARIADIC)
        byte(7);
    byte(0);
    if (method)
        byte(0);
    size_t base_record = at - start;
    byte(8);
    memcpy(image + at, "int", 4);
    at += 4;
    size_t const_record = at - start;
    byte(6);
    size_t const_reference = at;
    at += 4;
    size_t pointer_record = at - start;
    byte(5);
    size_t pointer_reference = at;
    at += 4;
    size_t array_record = at - start;
    byte(9);
    byte(0);
    put(start + (dwarf64 ? 4 : 0), dwarf64 ? 8 : 4, at - start - (dwarf64 ? 12 : 4));
    if (variant != CALL_ABSENT_RETURN)
        put(result_reference, 4, base_record);
    if (explicit_reference) {
        put(explicit_reference, 4, variant == CALL_ARRAY_PARAM ? array_record : base_record);
        if (variant == CALL_DUPLICATE_TYPE)
            put(explicit_reference + 4, 4, base_record);
    }
    put(const_reference, 4, variant == CALL_METHOD_POINTER_CONST ? pointer_record :
        method ? class_record : base_record);
    put(pointer_reference, 4, variant == CALL_METHOD_POINTER_CONST ? class_record : const_record);
    if (method)
        put(object_type, 4, variant == CALL_METHOD_POINTER_CONST ? const_record : pointer_record);
    section(1, start, at - start);

    at = 131072;
    schema(1, 0x11, true);
    attribute(0x13, variant == CALL_IMPLICIT_LANGUAGE ? TB_SYMBOL_FORM_IMPLICIT_CONST : TB_SYMBOL_FORM_DATA2);
    if (variant == CALL_IMPLICIT_LANGUAGE)
        byte(4);
    attribute(0, 0);
    schema(2, 0x2e, true);
    attribute(0x03, TB_SYMBOL_FORM_STRING);
    if (variant != CALL_ABSENT_RETURN)
        attribute(0x49, TB_SYMBOL_FORM_REF4);
    if (method)
        attribute(0x64, TB_SYMBOL_FORM_REF4);
    if (variant != CALL_C_UNPROTOTYPED)
        attribute(0x27, variant == CALL_BAD_FLAG ? TB_SYMBOL_FORM_DATA1 : TB_SYMBOL_FORM_FLAG_PRESENT);
    if (variant == CALL_METHOD_LVALUE || variant == CALL_REF_CONFLICT)
        attribute(0x77, TB_SYMBOL_FORM_FLAG_PRESENT);
    if (variant == CALL_REF_CONFLICT)
        attribute(0x78, TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(0, 0);
    schema(3, 0x05, false);
    if (variant != CALL_MISSING_PARAM)
        attribute(0x49, TB_SYMBOL_FORM_REF4);
    if (variant == CALL_DUPLICATE_TYPE)
        attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(4, 0x05, false);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0x34, TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(0, 0);
    schema(5, 0x0f, false);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(6, 0x26, false);
    attribute(0x49, TB_SYMBOL_FORM_REF4);
    attribute(0, 0);
    schema(7, 0x18, false);
    attribute(0, 0);
    schema(8, 0x24, false);
    attribute(0x03, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    schema(9, 0x01, false);
    attribute(0, 0);
    schema(10, 0x13, true);
    attribute(0x03, TB_SYMBOL_FORM_STRING);
    attribute(0, 0);
    byte(0);
    section(2, 131072, at - 131072);
}


static TbSymbolDwarfCallableStatus_e drive(TbSymbolDwarfCallable_t *callable, unsigned *turns)
{
    TbSymbolDwarfCallableStatus_e status = TB_SYMBOL_DWARF_CALLABLE_PENDING;
    *turns = 0;
    while (status == TB_SYMBOL_DWARF_CALLABLE_PENDING) {
        CHECK(++*turns < 1000000);
        TbSymbolDwarfCallableView_t view;
        CHECK(!tb_symbol_dwarf_callable_view(callable, &view));
        inspected = 0;
        status = tb_symbol_dwarf_callable_step(callable, 257);
        CHECK(inspected <= 257);
    }
    return status;
}


static void retire(TbSymbolDwarfCallable_t *callable, TbSymbolBudget_t *budget)
{
    unsigned calls = 0;
    CHECK(!tb_symbol_dwarf_callable_discard(callable));
    TbSymbolDwarfCallableView_t view;
    CHECK(!tb_symbol_dwarf_callable_view(callable, &view));
    while (!tb_symbol_dwarf_callable_discard(callable))
        CHECK(++calls < 100000);
    CHECK(budget->used == 0);
}


static bool equal(TbSymbolIndexText_t value, const char *text)
{
    size_t bytes = strlen(text);
    return value.available && value.text.bytes == bytes &&
        (!bytes || memcmp(value.text.data, text, bytes) == 0);
}


static void fault_checks(TbSymbolDwarfCallableRequest_t request)
{
    TbSymbolBudget_t budget;
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    measured = &budget;
    peak = 0;
    TbSymbolDwarfCallable_t *callable = tb_symbol_dwarf_callable_create(request, &budget);
    CHECK(callable);
    unsigned turns;
    CHECK(drive(callable, &turns) == TB_SYMBOL_DWARF_CALLABLE_READY);
    TbSymbolDwarfCallableView_t view;
    CHECK(tb_symbol_dwarf_callable_view(callable, &view));
    size_t signature_bytes = view.signature.text.bytes;
    size_t required = peak;
    measured = NULL;
    retire(callable, &budget);
    for (size_t limit = required - 1; limit <= required; ++limit) {
        CHECK(tb_symbol_budget_init(&budget, limit));
        callable = tb_symbol_dwarf_callable_create(request, &budget);
        CHECK(callable);
        unsigned steps;
        CHECK(drive(callable, &steps) == (limit == required ? TB_SYMBOL_DWARF_CALLABLE_READY :
            TB_SYMBOL_DWARF_CALLABLE_RESOURCE));
        retire(callable, &budget);
    }
    TbSymbolBudget_t parent;
    CHECK(tb_symbol_budget_init(&parent, required - 1));
    CHECK(tb_symbol_budget_init_child(&budget, required, &parent));
    callable = tb_symbol_dwarf_callable_create(request, &budget);
    CHECK(callable);
    unsigned steps;
    CHECK(drive(callable, &steps) == TB_SYMBOL_DWARF_CALLABLE_RESOURCE);
    retire(callable, &budget);
    CHECK(parent.used == 0);
    CHECK(tb_symbol_budget_init(&budget, 64 * 1024 * 1024));
    bool success = false;
    for (long allocation = 0; allocation < 1000 && !success; ++allocation) {
        fail_after = allocation;
        callable = tb_symbol_dwarf_callable_create(request, &budget);
        if (callable) {
            TbSymbolDwarfCallableStatus_e status = drive(callable, &steps);
            success = status == TB_SYMBOL_DWARF_CALLABLE_READY;
            CHECK(success || status == TB_SYMBOL_DWARF_CALLABLE_RESOURCE);
            CHECK(tb_symbol_dwarf_callable_view(callable, &view) == success);
            retire(callable, &budget);
        }
        CHECK(budget.used == 0);
        fail_after = -1;
    }
    CHECK(success);
    for (unsigned cancel = 0; cancel < turns; ++cancel) {
        callable = tb_symbol_dwarf_callable_create(request, &budget);
        CHECK(callable);
        for (unsigned step = 0; step < cancel; ++step)
            CHECK(tb_symbol_dwarf_callable_step(callable, 257) == TB_SYMBOL_DWARF_CALLABLE_PENDING);
        uint64_t progress = tb_symbol_dwarf_callable_progress(callable);
        CHECK(tb_symbol_dwarf_callable_step(callable, 63) == TB_SYMBOL_DWARF_CALLABLE_INVALID);
        CHECK(tb_symbol_dwarf_callable_step(callable, 65537) == TB_SYMBOL_DWARF_CALLABLE_INVALID);
        CHECK(tb_symbol_dwarf_callable_progress(callable) == progress);
        CHECK(tb_symbol_dwarf_callable_cancel(callable));
        CHECK(tb_symbol_dwarf_callable_step(callable, 257) == TB_SYMBOL_DWARF_CALLABLE_CANCELLED);
        CHECK(!tb_symbol_dwarf_callable_view(callable, &view));
        retire(callable, &budget);
    }
    callable = tb_symbol_dwarf_callable_create(request, &budget);
    CHECK(callable);
    blocked = true;
    unsigned unchanged = 0;
    for (unsigned step = 0; step < 10000 && unchanged < 10; ++step) {
        uint64_t progress = tb_symbol_dwarf_callable_progress(callable);
        CHECK(tb_symbol_dwarf_callable_step(callable, 257) == TB_SYMBOL_DWARF_CALLABLE_PENDING);
        unchanged = progress == tb_symbol_dwarf_callable_progress(callable) ? unchanged + 1 : 0;
    }
    CHECK(unchanged == 10);
    blocked = false;
    CHECK(drive(callable, &steps) == TB_SYMBOL_DWARF_CALLABLE_READY);
    retire(callable, &budget);
    callable = tb_symbol_dwarf_callable_create(request, &budget);
    CHECK(callable);
    read_error = true;
    CHECK(drive(callable, &steps) == TB_SYMBOL_DWARF_CALLABLE_OPERATIONAL);
    read_error = false;
    retire(callable, &budget);
    for (size_t bytes = signature_bytes - 1; bytes <= signature_bytes; ++bytes) {
        TbSymbolDwarfCallableRequest_t limited = request;
        limited.signature_bytes = bytes;
        callable = tb_symbol_dwarf_callable_create(limited, &budget);
        CHECK(callable && drive(callable, &steps) == (bytes == signature_bytes ?
            TB_SYMBOL_DWARF_CALLABLE_READY : TB_SYMBOL_DWARF_CALLABLE_RESOURCE));
        retire(callable, &budget);
    }
    TbSymbolDwarfCallableRequest_t limited = request;
    limited.signature_bytes = 0;
    CHECK(!tb_symbol_dwarf_callable_create(limited, &budget) && budget.used == 0);
    printf("callable faults: %u cancellation points; peak %zu bytes; signature %zu bytes\n",
        turns, required, signature_bytes);
}


static void run(CallableFixture_e variant)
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
            .units         = 1,
            .abbreviations = 1,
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
        semantic_status = tb_symbol_dwarf_semantics_step(semantics, 17);
    CHECK(semantic_status == TB_SYMBOL_SEMANTIC_READY);
    TbSymbolDwarfCallableRequest_t request = {
        .type = {
            .names = {
                .sources             = sources,
                .semantics           = semantics,
                .directory           = view,
                .string_section      = UINT64_MAX,
                .line_string_section = UINT64_MAX,
                .offset_section      = UINT64_MAX,
                .descriptor          = descriptor,
                .text_bytes          = 1024 * 1024
            },
            .limits = semantic_request.limits,
            .nodes  = 16
        },
        .parameters           = 32,
        .relationship_records = 64,
        .signature_bytes      = 1024 * 1024
    };
    TbSymbolDwarfCallable_t *callable = tb_symbol_dwarf_callable_create(request, &construction);
    CHECK(callable);
    unsigned turns;
    TbSymbolDwarfCallableStatus_e status = drive(callable, &turns);
    TbSymbolDwarfCallableStatus_e expected = variant == CALL_REF_CONFLICT || variant == CALL_DUPLICATE_TYPE ?
        TB_SYMBOL_DWARF_CALLABLE_CONFLICT : variant == CALL_BAD_FLAG ? TB_SYMBOL_DWARF_CALLABLE_MALFORMED :
        variant == CALL_UNKNOWN_LANGUAGE || variant == CALL_UNNAMED ? TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED :
        variant == CALL_MISSING_PARAM || variant == CALL_ARRAY_PARAM || variant == CALL_ARTIFICIAL ||
        variant == CALL_C_UNPROTOTYPED || (version == 4 && (variant == CALL_METHOD ||
            variant == CALL_METHOD_LVALUE || variant == CALL_METHOD_POINTER_CONST)) ?
        TB_SYMBOL_DWARF_CALLABLE_PARTIAL : TB_SYMBOL_DWARF_CALLABLE_READY;
    if (status != expected) {
        TbSymbolDwarfCallableFailure_t failure = tb_symbol_dwarf_callable_failure(callable);
        fprintf(stderr, "variant=%u width=%u version=%u dwarf64=%u "
            "status=%u expected=%u stage=%u recipe=%u\n",
            (unsigned)variant, width, version, dwarf64, (unsigned)status, (unsigned)expected,
            (unsigned)failure.stage, (unsigned)failure.recipe.status);
    }
    CHECK(status == expected);
    TbSymbolDwarfCallableView_t result;
    if (status == TB_SYMBOL_DWARF_CALLABLE_READY || status == TB_SYMBOL_DWARF_CALLABLE_PARTIAL) {
        CHECK(tb_symbol_dwarf_callable_view(callable, &result));
        CHECK(result.signature.available && result.signature.text.bytes);
        if (variant == CALL_NORMAL || variant == CALL_C_PROTOTYPED || variant == CALL_IMPLICIT_LANGUAGE)
            CHECK(equal(result.signature, "f(explicit(int)) -> int; member=ordinary"));
        if (variant == CALL_EMPTY)
            CHECK(equal(result.signature, "f() -> int; member=ordinary"));
        if (variant == CALL_ABSENT_RETURN)
            CHECK(equal(result.signature, "f(explicit(int)) -> no_recorded_return_type; member=ordinary"));
        if (variant == CALL_VARIADIC)
            CHECK(equal(result.signature, "f(explicit(int), unspecified) -> int; member=ordinary"));
        if (variant == CALL_ARTIFICIAL)
            CHECK(equal(result.signature, "f(artificial(int)) -> int; member=ordinary [partial]"));
        if (variant == CALL_MISSING_PARAM)
            CHECK(equal(result.signature, "f(explicit(missing_type)) -> int; member=ordinary [partial]"));
        if (variant == CALL_ARRAY_PARAM)
            CHECK(equal(result.signature, "f(explicit(partial_type)) -> int; member=ordinary [partial]"));
        if (variant == CALL_METHOD || variant == CALL_METHOD_LVALUE || variant == CALL_METHOD_POINTER_CONST) {
            CHECK(result.recipe.member == TB_SYMBOL_CALLABLE_INSTANCE_MEMBER &&
                result.recipe.method_cv_available);
            CHECK(result.recipe.method_const == (variant != CALL_METHOD_POINTER_CONST));
            CHECK(result.recipe.object_parameter == 0 && result.recipe.parameter_count == 2);
            CHECK(result.recipe.ref_qualifier_available == (version == 5));
            if (variant == CALL_METHOD && version == 5)
                CHECK(equal(result.signature,
                    "Device::f(object(pointer(const(Device))), explicit(int)) -> int; "
                    "member=instance; cv=const; ref=none"));
            if (variant == CALL_METHOD_POINTER_CONST && version == 5)
                CHECK(equal(result.signature,
                    "Device::f(object(const(pointer(Device))), explicit(int)) -> int; "
                    "member=instance; cv=none; ref=none"));
            if (variant == CALL_METHOD_LVALUE && version == 5)
                CHECK(equal(result.signature,
                    "Device::f(object(pointer(const(Device))), explicit(int)) -> int; "
                    "member=instance; cv=const; ref=lvalue"));
        }
        if (variant == CALL_LONG_NAME) {
            CHECK(result.names.qualified.text.bytes == 70000 && result.signature.text.bytes > 70000);
            CHECK(memcmp(result.names.qualified.text.data, result.signature.text.data, 70000) == 0);
        }
        if (variant == CALL_BINARY_NAME) {
            CHECK(result.signature.text.data[0] == 'f' && result.signature.text.data[1] == 0xff &&
                result.signature.text.data[2] == '(');
        }
    } else {
        CHECK(!tb_symbol_dwarf_callable_view(callable, &result));
        if (variant == CALL_UNKNOWN_LANGUAGE || variant == CALL_UNNAMED) {
            TbSymbolDwarfCallableFailure_t failure = tb_symbol_dwarf_callable_failure(callable);
            CHECK(failure.stage == TB_SYMBOL_DWARF_CALLABLE_NAMES);
            CHECK(failure.names.qualification_status == (variant == CALL_UNNAMED ?
                TB_SYMBOL_QUALIFIED_UNNAMED : TB_SYMBOL_QUALIFIED_UNSUPPORTED));
        }
    }
    retire(callable, &construction);
    if (variant == CALL_NORMAL && width == 8 && version == 5 && little && !dwarf64)
        fault_checks(request);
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
                    for (CallableFixture_e variant = CALL_NORMAL; variant <= CALL_UNNAMED; ++variant) {
                        if (variant != CALL_IMPLICIT_LANGUAGE || version == 5)
                            run(variant);
                    }
                }
            }
        }
    }
    return 0;
}
