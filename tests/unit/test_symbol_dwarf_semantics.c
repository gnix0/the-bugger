#define _POSIX_C_SOURCE 200809L
#include "symbol/dwarf_semantics.h"
#include "../support/check.h"

#include <elf.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef enum {
    FAULT_NONE,
    FAULT_DUPLICATE,
    FAULT_CYCLE,
    FAULT_TAG,
    FAULT_PARENT,
    FAULT_FLAG,
    FAULT_INLINE,
    FAULT_HEADER,
    FAULT_INTERIOR,
    FAULT_MIXED
} FixtureFault_e;

static unsigned char image[8192];
static size_t at;
static unsigned width;
static unsigned version;
static TbSymbolByteOrder_e order;
static uint64_t function_record;
static uint64_t local_record;
static uint64_t inline_record;
static uint64_t data_record;
static uint64_t declaration_record;
static uint64_t second_unit;
static long fail_after = -1;
static bool no_reads;
static TbSymbolBudget_t *observed;
static size_t peak;
static size_t padding_dies;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
ssize_t __real_pread(int descriptor, void *buffer, size_t bytes, off_t offset);
void *__wrap_malloc(size_t bytes);
void *__wrap_calloc(size_t count, size_t bytes);
ssize_t __wrap_pread(int descriptor, void *buffer, size_t bytes, off_t offset);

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


ssize_t __wrap_pread(int descriptor, void *buffer, size_t bytes, off_t offset)
{
    CHECK(!no_reads);
    return __real_pread(descriptor, buffer, bytes, offset);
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


static size_t unit(void)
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


static void fixture(FixtureFault_e fault)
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

    at = 1024;
    size_t first = unit();
    function_record = at - 1024;
    byte(5);
    size_t function_reference = at;
    at += fault == FAULT_DUPLICATE ? 8 : 4;
    size_t inner_function = at - 1024;
    byte(9);
    local_record = at - 1024;
    byte(6);
    inline_record = at - 1024;
    byte(7);
    size_t origin_reference = at;
    at += 4;
    byte(0);
    byte(0);
    data_record = at - 1024;
    byte(8);
    size_t data_reference = at;
    at += 4;
    byte(0);
    put(first, 4, at - first - 4);

    second_unit = at - 1024;
    size_t second = unit();
    byte(2);
    declaration_record = at - 1024;
    byte(3);
    if (fault == FAULT_FLAG)
        byte(1);
    byte(fault == FAULT_INLINE ? 255 : 3);
    if (fault == FAULT_CYCLE) {
        put(at, 4, function_record);
        at += 4;
    }
    size_t data_declaration = at - 1024;
    byte(4);
    for (size_t i = 0; i < padding_dies; ++i)
        byte(6);
    byte(0);
    byte(0);
    put(second, 4, at - second - 4);
    if (fault == FAULT_HEADER)
        put(second + 4, 2, 6);
    put(function_reference, 4, fault == FAULT_INTERIOR ? declaration_record + 1 :
        fault == FAULT_MIXED ? inner_function : declaration_record);
    if (fault == FAULT_DUPLICATE)
        put(function_reference + 4, 4, declaration_record);
    put(origin_reference, 4, declaration_record);
    put(data_reference, 4, data_declaration);
    section(1, 1024, at - 1024);
    section(2, 3072, 0);

    at = 4096;
    schema(1, 0x11, true);
    attribute(0, 0);
    schema(2, fault == FAULT_PARENT ? 0x48 : 0x39, true);
    attribute(0, 0);
    schema(3, fault == FAULT_TAG ? 0x34 : 0x2e, false);
    attribute(0x3c, fault == FAULT_FLAG ? TB_SYMBOL_FORM_DATA1 : TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(0x20, TB_SYMBOL_FORM_DATA1);
    if (fault == FAULT_CYCLE)
        attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0, 0);
    schema(4, 0x34, false);
    attribute(0x3c, TB_SYMBOL_FORM_FLAG_PRESENT);
    attribute(0, 0);
    schema(5, 0x2e, true);
    attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
    if (fault == FAULT_DUPLICATE)
        attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0, 0);
    schema(6, 0x34, false);
    attribute(0, 0);
    schema(7, 0x1d, false);
    attribute(0x31, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0, 0);
    schema(8, 0x34, false);
    attribute(0x47, TB_SYMBOL_FORM_REF_ADDR);
    attribute(0, 0);
    schema(9, 0x2e, true);
    attribute(0, 0);
    byte(0);
    section(3, 4096, at - 4096);
}


static TbSymbolDwarfSemanticStatus_e finish(TbSymbolDwarfSemantics_t *semantics, size_t steps)
{
    no_reads = true;
    TbSymbolDwarfSemanticStatus_e status = TB_SYMBOL_SEMANTIC_PENDING;
    for (unsigned turn = 0; turn < 100000 && status == TB_SYMBOL_SEMANTIC_PENDING; ++turn) {
        TbSymbolDwarfSemanticView_t view;
        CHECK(!tb_symbol_dwarf_semantics_view(semantics, &view));
        status = tb_symbol_dwarf_semantics_step(semantics, steps);
    }
    CHECK(status != TB_SYMBOL_SEMANTIC_PENDING);
    no_reads = false;
    return status;
}


static void discard(TbSymbolDwarfSemantics_t *semantics, TbSymbolBudget_t *budget)
{
    unsigned calls = 0;
    while (!tb_symbol_dwarf_semantics_discard(semantics)) {
        CHECK(++calls < 100);
        TbSymbolDwarfSemanticView_t view;
        CHECK(!tb_symbol_dwarf_semantics_view(semantics, &view));
    }
    CHECK(!budget->used);
}


static void run(FixtureFault_e fault)
{
    fixture(fault);
    char temporary[] = "/tmp/tb-dwarf-semantics-XXXXXX";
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
    TbSymbolBudget_t construction;
    CHECK(tb_symbol_budget_init(&cache, 16 * 1024 * 1024));
    TbSymbolBudget_t aggregate;
    CHECK(tb_symbol_budget_init(&aggregate, 16 * 1024 * 1024));
    CHECK(tb_symbol_budget_init_child(&construction, 16 * 1024 * 1024, &aggregate));
    TbSymbolSections_t *directory = tb_symbol_sections_create(backing, descriptor, &cache);
    CHECK(directory);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    while (outcome == TB_SYMBOL_PENDING)
        outcome = tb_symbol_sections_step(directory, 64);
    TbSymbolSectionsView_t view;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(directory, &view));
    TbSymbolDwarfSourceSelection_t selections[] = {
        {
            .section_index  = 1,
            .abbrev_section = 3,
            .kind           = TB_SYMBOL_DWARF_INFO
        },
        {
            .section_index  = 2,
            .abbrev_section = 3,
            .kind           = TB_SYMBOL_DWARF_INFO
        }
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
        .selections = selections,
        .count      = 2,
        .descriptor = descriptor,
        .limits = {
            .scopes        = 2,
            .units         = 2,
            .abbreviations = 2,
            .dies          = 20 + padding_dies,
            .attributes    = 20
        }
    };
    TbSymbolDwarfSources_t *sources = tb_symbol_dwarf_sources_create(source_request, &cache);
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
    TbSymbolDwarfSemanticsRequest_t request = {
        .sources = sources,
        .selected = {
            .backing       = backing,
            .section_index = 1,
            .unit_offset   = 0,
            .record_offset = function_record,
            .entry_index   = UINT64_MAX
        },
        .associations      = associations,
        .association_count = 2,
        .limits = {
            .scope_nodes        = 20,
            .scope_edges        = 40,
            .relationship_nodes = 20,
            .inline_facts       = 20
        }
    };
    if (padding_dies)
        request.limits.relationship_nodes = padding_dies;

    if (fault == FAULT_FLAG || fault == FAULT_INLINE) {
        request.selected.unit_offset   = second_unit;
        request.selected.record_offset = declaration_record;
    }
    TbSymbolDwarfSemanticsRequest_t invalid = request;
    invalid.limits.scope_edges = 0;
    CHECK(!tb_symbol_dwarf_semantics_create(invalid, &construction) && !construction.used);
    invalid = request;
    ++invalid.selected.backing.key.inode;
    CHECK(!tb_symbol_dwarf_semantics_create(invalid, &construction) && !construction.used);

    observed = &construction;
    peak = 0;
    TbSymbolDwarfSemantics_t *semantics = tb_symbol_dwarf_semantics_create(request, &construction);
    CHECK(semantics);
    CHECK(tb_symbol_dwarf_semantics_step(semantics, 0) == TB_SYMBOL_SEMANTIC_INVALID);
    CHECK(tb_symbol_dwarf_semantics_step(semantics, 257) == TB_SYMBOL_SEMANTIC_INVALID);
    CHECK(tb_symbol_dwarf_semantics_progress(semantics) == 0);
    TbSymbolDwarfSemanticStatus_e status = finish(semantics, 1);
    if (fault != FAULT_NONE) {
        TbSymbolDwarfSemanticFailure_t failure = tb_symbol_dwarf_semantics_failure(semantics);
        if (fault == FAULT_DUPLICATE) {
            CHECK(status == TB_SYMBOL_SEMANTIC_CONFLICT && failure.stage == TB_SYMBOL_SEMANTIC_ENTITY);
        } else if (fault == FAULT_CYCLE) {
            CHECK(status == TB_SYMBOL_SEMANTIC_CONFLICT && failure.graph_status == TB_SYMBOL_GRAPH_CYCLE);
        } else if (fault == FAULT_TAG) {
            CHECK(status == TB_SYMBOL_SEMANTIC_CONFLICT &&
                  failure.graph.relation_status == TB_SYMBOL_RELATION_TAG_MISMATCH);
        } else if (fault == FAULT_PARENT) {
            CHECK(status == TB_SYMBOL_SEMANTIC_UNSUPPORTED && failure.stage == TB_SYMBOL_SEMANTIC_LOCALITY);
        } else if (fault == FAULT_FLAG) {
            CHECK(status == TB_SYMBOL_SEMANTIC_MALFORMED && failure.stage == TB_SYMBOL_SEMANTIC_ENTITY);
        } else if (fault == FAULT_INLINE) {
            CHECK(status == TB_SYMBOL_SEMANTIC_UNSUPPORTED && failure.stage == TB_SYMBOL_SEMANTIC_INLINE);
        } else if (fault == FAULT_INTERIOR) {
            CHECK(status == TB_SYMBOL_SEMANTIC_DEPENDENCY &&
                  failure.graph.relation_status == TB_SYMBOL_RELATION_MISSING_TARGET);
        } else if (fault == FAULT_MIXED) {
            CHECK(status == TB_SYMBOL_SEMANTIC_CONFLICT && failure.scope_status == TB_SYMBOL_SCOPE_CYCLE);
        } else {
            CHECK(status == TB_SYMBOL_SEMANTIC_UNSUPPORTED &&
                  failure.graph.relation_status == TB_SYMBOL_RELATION_UNSUPPORTED);
        }
        discard(semantics, &construction);
    } else {
        TbSymbolDwarfSemanticView_t semantic;
        CHECK(status == TB_SYMBOL_SEMANTIC_READY && tb_symbol_dwarf_semantics_view(semantics, &semantic));
        CHECK(semantic.role == TB_SYMBOL_ROLE_DEFINITION &&
              semantic.entity.kind == TB_SYMBOL_ENTITY_FUNCTION);
        CHECK(semantic.locality.value == TB_SYMBOL_SCOPE_NONLOCAL);
        CHECK(semantic.scopes.nodes[0].relationships.count == 2);
        CHECK(semantic.selected.entry_index != UINT64_MAX && !semantic.inline_scope.selected_abstract);
        TbSymbolReferenceTarget_t last_proof = semantic.scopes.nodes[semantic.scopes.node_count - 1].record;
        uint64_t turns = tb_symbol_dwarf_semantics_progress(semantics);
        size_t high_water = peak;
        if (padding_dies) {
            /* Extra unrelated DIEs must not multiply retained proof capacity. */
            CHECK(high_water < 1024 * 1024);
            printf("PASS compact retained proofs: %zu-byte peak with %zu unrelated DIEs\n",
                   high_water, padding_dies);
        }
        discard(semantics, &construction);

        construction.limit = high_water;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_READY);
        discard(semantics, &construction);
        construction.limit = high_water - 1;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_RESOURCE);
        TbSymbolDwarfSemanticFailure_t proof_failure = tb_symbol_dwarf_semantics_failure(semantics);
        CHECK(proof_failure.stage == TB_SYMBOL_SEMANTIC_ALLOCATION);
        CHECK(proof_failure.record.section_index == last_proof.section_index &&
              proof_failure.record.unit_offset == last_proof.unit_offset &&
              proof_failure.record.record_offset == last_proof.record_offset);
        discard(semantics, &construction);
        construction.limit = 16 * 1024 * 1024;
        aggregate.limit = high_water - 1;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_RESOURCE);
        discard(semantics, &construction);
        CHECK(!aggregate.used);
        aggregate.limit = 16 * 1024 * 1024;

        TbSymbolDwarfSemanticsRequest_t large = request;
        large.limits = (TbSymbolDwarfSemanticLimits_t) {
            .scope_nodes        = SIZE_MAX,
            .scope_edges        = SIZE_MAX,
            .relationship_nodes = SIZE_MAX,
            .inline_facts       = SIZE_MAX
        };
        semantics = tb_symbol_dwarf_semantics_create(large, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_READY);
        discard(semantics, &construction);

        bool complete_allocations = false;
        for (long allocation = 0; allocation < 100; ++allocation) {
            fail_after = allocation;
            semantics = tb_symbol_dwarf_semantics_create(request, &construction);
            status = semantics ? finish(semantics, 31) : TB_SYMBOL_SEMANTIC_RESOURCE;
            fail_after = -1;
            CHECK(status == TB_SYMBOL_SEMANTIC_READY || status == TB_SYMBOL_SEMANTIC_RESOURCE);
            discard(semantics, &construction);
            if (status == TB_SYMBOL_SEMANTIC_READY) {
                complete_allocations = true;
                break;
            }
        }
        CHECK(complete_allocations);
        for (uint64_t stop = 0; stop <= turns; ++stop) {
            semantics = tb_symbol_dwarf_semantics_create(request, &construction);
            CHECK(semantics);
            no_reads = true;
            status = TB_SYMBOL_SEMANTIC_PENDING;
            for (uint64_t turn = 0; turn < stop && status == TB_SYMBOL_SEMANTIC_PENDING; ++turn)
                status = tb_symbol_dwarf_semantics_step(semantics, 1);
            if (status == TB_SYMBOL_SEMANTIC_PENDING) {
                CHECK(tb_symbol_dwarf_semantics_cancel(semantics));
                CHECK(tb_symbol_dwarf_semantics_step(semantics, 1) == TB_SYMBOL_SEMANTIC_CANCELLED);
            }
            no_reads = false;
            discard(semantics, &construction);
        }
        for (unsigned limit = 0; limit < 3; ++limit) {
            TbSymbolDwarfSemanticsRequest_t bounded = request;
            if (limit == 0)
                bounded.limits.scope_nodes = 1;
            if (limit == 1)
                bounded.limits.scope_edges = 1;
            if (limit == 2)
                bounded.limits.relationship_nodes = 1;
            semantics = tb_symbol_dwarf_semantics_create(bounded, &construction);
            CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_RESOURCE);
            discard(semantics, &construction);
        }
        request.selected.record_offset = local_record;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_READY);
        CHECK(tb_symbol_dwarf_semantics_view(semantics, &semantic));
        CHECK(semantic.entity.kind == TB_SYMBOL_ENTITY_DATA &&
              semantic.locality.value == TB_SYMBOL_SCOPE_LOCAL);
        discard(semantics, &construction);
        request.selected.record_offset = inline_record;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_READY);
        CHECK(tb_symbol_dwarf_semantics_view(semantics, &semantic) &&
              semantic.inline_scope.selected_concrete);
        CHECK(semantic.role == TB_SYMBOL_ROLE_INLINE_INSTANCE && semantic.inline_scope.count == 2);
        discard(semantics, &construction);
        request.limits.inline_facts = 1;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_RESOURCE);
        discard(semantics, &construction);
        request.limits.inline_facts = 20;
        request.selected.record_offset = data_record;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_READY);
        CHECK(tb_symbol_dwarf_semantics_view(semantics, &semantic));
        CHECK(semantic.role == TB_SYMBOL_ROLE_DEFINITION &&
              semantic.locality.value == TB_SYMBOL_SCOPE_NONLOCAL);
        discard(semantics, &construction);
        request.selected.unit_offset = second_unit;
        request.selected.record_offset = declaration_record;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_READY);
        CHECK(tb_symbol_dwarf_semantics_view(semantics, &semantic));
        CHECK(semantic.role == TB_SYMBOL_ROLE_DECLARATION && semantic.inline_scope.selected_abstract);
        discard(semantics, &construction);
        request.selected.unit_offset = 0;
        request.selected.record_offset = data_record;
        request.association_count = 0;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_DEPENDENCY);
        CHECK(tb_symbol_dwarf_semantics_failure(semantics).graph.relation_status ==
              TB_SYMBOL_RELATION_DEPENDENCY);
        discard(semantics, &construction);
        request.association_count = 2;
        associations[0].info_scope = 1;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_DEPENDENCY);
        CHECK(tb_symbol_dwarf_semantics_failure(semantics).graph.relation_status == TB_SYMBOL_RELATION_RANGE);
        discard(semantics, &construction);
        associations[0].info_scope = SIZE_MAX;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_INVALID);
        CHECK(tb_symbol_dwarf_semantics_failure(semantics).stage == TB_SYMBOL_SEMANTIC_ASSOCIATION);
        discard(semantics, &construction);
        associations[0].info_scope = 0;
        associations[1].source_scope = 0;
        semantics = tb_symbol_dwarf_semantics_create(request, &construction);
        CHECK(semantics && finish(semantics, 31) == TB_SYMBOL_SEMANTIC_CONFLICT);
        CHECK(tb_symbol_dwarf_semantics_failure(semantics).stage == TB_SYMBOL_SEMANTIC_ASSOCIATION);
        discard(semantics, &construction);
    }
    CHECK(!aggregate.used);
    observed = NULL;
    unsigned cleanup = 0;
    while (!tb_symbol_dwarf_sources_discard(sources))
        CHECK(++cleanup < 100);
    tb_symbol_sections_destroy(directory);
    CHECK(!cache.used && close(descriptor) == 0 && unlink(temporary) == 0);
}


int main(void)
{
    for (width = 4; width <= 8; width += 4) {
        for (version = 4; version <= 5; ++version) {
            for (unsigned endian = 0; endian < 2; ++endian) {
                order = endian == 0 ? TB_SYMBOL_LITTLE_ENDIAN : TB_SYMBOL_BIG_ENDIAN;
                for (unsigned fault = FAULT_NONE; fault <= FAULT_MIXED; ++fault)
                    run((FixtureFault_e)fault);
            }
        }
    }

    width        = 4;
    version      = 5;
    order        = TB_SYMBOL_LITTLE_ENDIAN;
    padding_dies = 512;
    run(FAULT_NONE);
    return 0;
}
