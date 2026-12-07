#define _POSIX_C_SOURCE 200809L
#include "symbol/discovery.h"
#include "symbol/record_details.h"
#include "symbol/source_locations_wire.h"
#include "symbol/helper.h"
#include "symbol/protocol.h"
#include "symbol/worker.h"
#include "../support/check.h"

#include <fcntl.h>
#include <gelf.h>
#include <libelf.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned char payload[TB_SYMBOL_WIRE_MAX_PAYLOAD];
static unsigned char arguments[TB_SYMBOL_WIRE_MAX_PAYLOAD];

typedef struct {
    TbSymbolHelper_t              *helper;
    TbSymbolBudget_t               storage_account;
    TbSymbolStorage_t             *storage;
    TbSymbolStorageKey_t           root_key;
    TbSymbolStorageInfo_t          backing;
    TbSymbolDiscoveryBuild_t       build;
    TbSymbolDwarfSourceSelection_t selections[16];
    TbSymbolDwarfInfoAssociation_t associations[16];
    char                           root[64];
    TbSymbolRecordId_t             selected;
    uint64_t                       sequence;
    uint64_t                       query_generation;
    uint64_t                       committed_query;
    bool                           fold_names;
    bool                           complete[256];
    bool                           released[256];
    TbSymbolOutcome_e              outcomes[256];
    uint32_t                       details[256];
    size_t                         length;
    size_t                         compiled_sets;
} Fixture_t;

static bool emit(void *context, const TbSymbolWorkIdentity_t *identity, TbSymbolHelperResult_t result)
{
    Fixture_t *fixture = context;
    CHECK(identity->request < 256 && !fixture->complete[identity->request]);
    CHECK(result.descriptor == -1 && result.length <= sizeof(payload));
    fixture->complete[identity->request] = true;
    fixture->outcomes[identity->request] = result.outcome;
    fixture->details[identity->request] = result.detail;
    if (result.outcome == TB_SYMBOL_SUCCESS) {
        if (result.length)
            memcpy(payload, result.payload, result.length);
        fixture->length = result.length;
    }

    return true;
}


static bool released(void *context, const TbSymbolWorkIdentity_t *identity, uint64_t generation)
{
    Fixture_t *fixture = context;
    CHECK(identity->request < 256 && fixture->complete[identity->request]);
    CHECK(!fixture->released[identity->request]);
    CHECK(generation == tb_symbol_helper_process_generation(fixture->helper));
    fixture->released[identity->request] = true;

    return true;
}


static void pump(Fixture_t *fixture)
{
    tb_symbol_helper_pump_with_release(fixture->helper, emit, released, fixture);
    struct pollfd descriptors[2];
    size_t count = tb_symbol_helper_pollfds(fixture->helper, descriptors);
    CHECK(poll(descriptors, (nfds_t)count, tb_symbol_helper_timeout(fixture->helper, 1)) >= 0);
}


static void wait_for(Fixture_t *fixture, uint64_t request, bool release)
{
    for (unsigned turn = 0; turn < 200000; ++turn) {
        if (fixture->complete[request] && (!release || fixture->released[request]))
            return;
        CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
        pump(fixture);
    }
    CHECK(false);
}


static TbSymbolWorkIdentity_t identity(Fixture_t *fixture, uint64_t consumer)
{
    return (TbSymbolWorkIdentity_t) {
        .request    = ++fixture->sequence,
        .consumer   = consumer,
        .revision   = 7,
        .generation = 11
    };
}


static void start(Fixture_t *fixture, const char *executable)
{
    if (!fixture->helper) {
        TbSymbolHelperConfig_t config;
        tb_symbol_helper_defaults(&config);
        config.decoder_bytes = 64 * 1024 * 1024;
        config.discovery_entries = 2;
        fixture->helper = tb_symbol_helper_create(&config, NULL);
        CHECK(fixture->helper);
    }
    CHECK(tb_symbol_helper_start(fixture->helper, executable));
    for (unsigned turn = 0; turn < 10000 &&
         tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_READY; ++turn) {
        pump(fixture);
    }
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
}


static void stop(Fixture_t *fixture)
{
    tb_symbol_helper_close(fixture->helper);
    for (unsigned turn = 0; turn < 10000 && tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_IDLE;
         ++turn) {
        pump(fixture);
    }
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_IDLE);
}


static void frozen(Fixture_t *fixture, const char *path)
{
    CHECK(tb_symbol_budget_init(&fixture->storage_account, 1024 * 1024));
    CHECK(snprintf(fixture->root, sizeof(fixture->root), "/tmp/tb-discovery-XXXXXX") > 0);
    CHECK(mkdtemp(fixture->root) && rmdir(fixture->root) == 0);
    fixture->storage = tb_symbol_storage_create(fixture->root, NULL, &fixture->storage_account);
    CHECK(fixture->storage);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_storage_step(fixture->storage);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_storage_key(fixture->storage, &fixture->root_key));
    int writer = tb_symbol_storage_writer(fixture->storage, 1);
    int input = open(path, O_RDONLY | O_CLOEXEC);
    CHECK(writer >= 0 && input >= 0);
    unsigned char bytes[4096];
    ssize_t count;
    while ((count = read(input, bytes, sizeof(bytes))) > 0)
        CHECK(write(writer, bytes, (size_t)count) == count);
    CHECK(count == 0 && close(input) == 0 && fchmod(writer, 0400) == 0 && close(writer) == 0);
    CHECK(tb_symbol_storage_info(fixture->storage, 1, &fixture->backing));
}


static void recipe(Fixture_t *fixture, const char *path)
{
    CHECK(elf_version(EV_CURRENT) != EV_NONE);
    int descriptor = open(path, O_RDONLY | O_CLOEXEC);
    CHECK(descriptor >= 0);
    Elf *elf = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(elf);
    size_t names;
    CHECK(elf_getshdrstrndx(elf, &names) == 0);
    size_t count = 0;
    uint64_t abbreviation = UINT64_MAX;
    uint64_t strings = UINT64_MAX;
    uint64_t line_strings = UINT64_MAX;
    uint64_t offsets = UINT64_MAX;
    uint64_t lines = UINT64_MAX;
    Elf_Scn *section = NULL;
    while ((section = elf_nextscn(elf, section))) {
        GElf_Shdr header;
        CHECK(gelf_getshdr(section, &header));
        const char *name = elf_strptr(elf, names, header.sh_name);
        CHECK(name);
        if (strcmp(name, ".debug_abbrev") == 0)
            abbreviation = elf_ndxscn(section);
        if (strcmp(name, ".debug_str") == 0)
            strings = elf_ndxscn(section);
        if (strcmp(name, ".debug_line_str") == 0)
            line_strings = elf_ndxscn(section);
        if (strcmp(name, ".debug_str_offsets") == 0)
            offsets = elf_ndxscn(section);
        if (strcmp(name, ".debug_line") == 0)
            lines = elf_ndxscn(section);
        if (strcmp(name, ".debug_info") == 0 || strcmp(name, ".debug_types") == 0) {
            CHECK(count < 16);
            fixture->selections[count++] = (TbSymbolDwarfSourceSelection_t) {
                .section_index = elf_ndxscn(section),
                .kind = strcmp(name, ".debug_info") == 0 ? TB_SYMBOL_DWARF_INFO : TB_SYMBOL_DWARF_TYPES
            };
        }
    }
    CHECK(elf_end(elf) == 0 && close(descriptor) == 0);
    size_t info = SIZE_MAX;
    for (size_t i = 0; i < count; ++i) {
        fixture->selections[i].abbrev_section = abbreviation;
        if (fixture->selections[i].kind == TB_SYMBOL_DWARF_INFO)
            info = i;
    }
    CHECK(info != SIZE_MAX);
    for (size_t i = 0; i < count; ++i) {
        fixture->associations[i] = (TbSymbolDwarfInfoAssociation_t) {
            .source_scope = i,
            .info_scope   = info
        };
    }

    fixture->build = (TbSymbolDiscoveryBuild_t) {
        .handle = 1,
        .capture = {
            .context          = 3,
            .revision         = 5,
            .content          = 7,
            .content_revision = 1,
            .slot             = 1,
            .backing          = fixture->backing
        },
        .root_key = fixture->root_key,
        .root     = fixture->root,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .provenance = TB_SYMBOL_SEARCH_DWARF,
        .origin_path = {
            .data  = (const unsigned char *)path,
            .bytes = strlen(path)
        },
        .entry_limit     = 100000,
        .index_bytes     = 16 * 1024 * 1024,
        .temporary_bytes = 16 * 1024 * 1024,
        .sources = {
            .scopes        = 16,
            .units         = 128,
            .abbreviations = 128,
            .dies          = 100000,
            .attributes    = 500000
        },
        .semantics = {
            .scope_nodes        = 64,
            .scope_edges        = 256,
            .relationship_nodes = 64,
            .inline_facts       = 64
        },
        .text_bytes          = 1024 * 1024,
        .line_entries        = 4096,
        .line_fields         = 16384,
        .line_rows           = 16384,
        .line_files          = 1024,
        .path_bytes          = 8192,
        .string_section      = strings,
        .line_string_section = line_strings,
        .offset_section      = offsets,
        .line_section        = lines,
        .selections          = fixture->selections,
        .selection_count     = count,
        .associations        = fixture->associations,
        .association_count   = count
    };
}


static TbSymbolWorkIdentity_t submit(Fixture_t *fixture, uint32_t operation, size_t bytes)
{
    TbSymbolWorkIdentity_t request = identity(fixture, 1);
    CHECK(tb_symbol_helper_submit(fixture->helper, &(TbSymbolHelperRequest_t) {
        .identity  = request,
        .operation = operation,
        .priority  = (operation == TB_SYMBOL_OPERATION_DISCOVERY_BUILD ||
                      operation == TB_SYMBOL_OPERATION_DISCOVERY_DETAILS ||
                      operation == TB_SYMBOL_OPERATION_SOURCE_LOCATIONS) ?
                     TB_SYMBOL_CONSTRUCTION : TB_SYMBOL_INTERACTIVE,
        .heavy     = operation != TB_SYMBOL_OPERATION_DISCOVERY_DROP &&
                     operation != TB_SYMBOL_OPERATION_DISCOVERY_USAGE,
        .arguments = arguments,
        .length    = bytes
    }) == TB_SYMBOL_ADMITTED);

    return request;
}


static void usage(Fixture_t *fixture, uint64_t indexes)
{
    uint64_t generation = tb_symbol_helper_process_generation(fixture->helper);
    tb_symbol_protocol_put(arguments, generation, 8);
    TbSymbolWorkIdentity_t request = submit(fixture, TB_SYMBOL_OPERATION_DISCOVERY_USAGE, 8);
    wait_for(fixture, request.request, true);
    CHECK(fixture->outcomes[request.request] == TB_SYMBOL_SUCCESS && fixture->length == 88);
    CHECK(memcmp(payload, "TBDM", 4) == 0 && tb_symbol_protocol_get(payload + 4, 4) == 1);
    CHECK(tb_symbol_protocol_get(payload + 8, 8) == generation);
    CHECK(tb_symbol_protocol_get(payload + 16, 8) == 64 * 1024 * 1024);
    CHECK(tb_symbol_protocol_get(payload + 24, 8) <= tb_symbol_protocol_get(payload + 32, 8));
    CHECK(tb_symbol_protocol_get(payload + 32, 8) <= tb_symbol_protocol_get(payload + 16, 8));
    CHECK(tb_symbol_protocol_get(payload + 40, 8) == indexes);
    CHECK(tb_symbol_protocol_get(payload + 48, 8) == indexes);
    CHECK(tb_symbol_protocol_get(payload + 56, 8) <= tb_symbol_protocol_get(payload + 24, 8));
    CHECK((indexes != 0) == (tb_symbol_protocol_get(payload + 56, 8) != 0));
    CHECK(tb_symbol_protocol_get(payload + 72, 8) <= tb_symbol_protocol_get(payload + 80, 8));
    CHECK(tb_symbol_protocol_get(payload + 80, 8) <= tb_symbol_protocol_get(payload + 64, 8));
}


static uint64_t build(Fixture_t *fixture, bool shared)
{
    size_t bytes = tb_symbol_discovery_build_size(fixture->build);
    CHECK(bytes && tb_symbol_discovery_build_encode(fixture->build, arguments, bytes));
    TbSymbolWorkIdentity_t request = submit(fixture, TB_SYMBOL_OPERATION_DISCOVERY_BUILD, bytes);
    uint64_t surviving = request.request;
    if (shared) {
        TbSymbolWorkIdentity_t interested = identity(fixture, 2);
        CHECK(tb_symbol_helper_attach(fixture->helper, request.request, interested));
        CHECK(tb_symbol_helper_cancel(fixture->helper, request));
        surviving = interested.request;
    }
    wait_for(fixture, request.request, true);
    wait_for(fixture, surviving, false);
    if (shared)
        CHECK(fixture->outcomes[request.request] == TB_SYMBOL_CANCELLED);
    CHECK(fixture->outcomes[surviving] == TB_SYMBOL_SUCCESS);
    TbSymbolDiscoveryReceipt_t receipt;
    CHECK(tb_symbol_discovery_receipt_decode(payload, fixture->length, &receipt));
    CHECK(receipt.handle == fixture->build.handle && receipt.capture.context == 3 &&
          receipt.capture.content == 7 && receipt.records > 0);
    CHECK(receipt.provenance == fixture->build.provenance);
    CHECK(receipt.process_generation == tb_symbol_helper_process_generation(fixture->helper));
    TbSymbolDiscoveryReceipt_t invalid;
    for (size_t truncated = 0; truncated < TB_SYMBOL_DISCOVERY_RECEIPT_BYTES; ++truncated)
        CHECK(!tb_symbol_discovery_receipt_decode(payload, truncated, &invalid));
    for (size_t i = 352; i < TB_SYMBOL_DISCOVERY_RECEIPT_BYTES; ++i) {
        payload[i] = 1;
        CHECK(!tb_symbol_discovery_receipt_decode(payload, fixture->length, &invalid));
        payload[i] = 0;
    }
    printf("%s profile=%u records=%llu\n", fixture->build.root, receipt.provenance,
           (unsigned long long)receipt.records);

    return receipt.records;
}


static TbSymbolOutcome_e window(Fixture_t *fixture, uint64_t handle, const char *name, const char *path,
    uint64_t *total)
{
    TbSymbolWorkIdentity_t request = identity(fixture, 3);
    TbSymbolDiscoveryWindow_t query = {
        .handle     = handle,
        .process_generation = fixture->query_generation ? fixture->query_generation :
                              tb_symbol_helper_process_generation(fixture->helper),
        .query      = request,
        .kinds      = TB_SYMBOL_SEARCH_FUNCTION | TB_SYMBOL_SEARCH_DATA,
        .roles      = TB_SYMBOL_SEARCH_DEFINITION,
        .provenance = TB_SYMBOL_SEARCH_DWARF | TB_SYMBOL_SEARCH_SYMTAB | TB_SYMBOL_SEARCH_DYNSYM,
        .origins    = TB_SYMBOL_SEARCH_PRIMARY | TB_SYMBOL_SEARCH_COMPANION,
        .name = {
            .text = {
                .data  = (const unsigned char *)name,
                .bytes = strlen(name)
            },
            .mode = TB_SYMBOL_MATCH_EXACT,
            .ascii_insensitive = fixture->fold_names
        },
        .path = {
            .text = {
                .data  = (const unsigned char *)path,
                .bytes = path ? strlen(path) : 0
            },
            .mode = TB_SYMBOL_MATCH_SUBSTRING
        },
        .filter_path = path != NULL
    };
    if (fixture->committed_query)
        query.query.request = fixture->committed_query;

    size_t bytes = tb_symbol_discovery_window_size(query);
    CHECK(bytes && tb_symbol_discovery_window_encode(query, arguments, bytes));
    CHECK(tb_symbol_helper_submit(fixture->helper, &(TbSymbolHelperRequest_t) {
        .identity  = request,
        .operation = TB_SYMBOL_OPERATION_DISCOVERY_QUERY,
        .priority  = TB_SYMBOL_INTERACTIVE,
        .heavy     = true,
        .arguments = arguments,
        .length    = bytes
    }) == TB_SYMBOL_ADMITTED);
    wait_for(fixture, request.request, true);
    TbSymbolOutcome_e outcome = fixture->outcomes[request.request];
    if (outcome != TB_SYMBOL_SUCCESS)
        return outcome;

    TbSymbolBudget_t account;
    CHECK(tb_symbol_budget_init(&account, TB_SYMBOL_WINDOW_BYTES));
    TbSymbolWindow_t *result = tb_symbol_window_decode(payload, fixture->length, &account);
    CHECK(result);
    do {
        outcome = tb_symbol_window_step(result);
    } while (outcome == TB_SYMBOL_PENDING);
    TbSymbolWindowView_t view;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_window_view(result, &view));
    CHECK(view.cursor.query.request == query.query.request &&
          view.cursor.capture.context == 3 && view.cursor.capture.content == 7);
    *total = view.cursor.total;
    for (size_t i = 0; i < (size_t)(view.cursor.end - view.cursor.begin); ++i) {
        TbSymbolWindowRow_t row;
        CHECK(tb_symbol_window_row(result, i, &row) && row.identity.content_id == 7);
        if (row.identity.kind == TB_SYMBOL_RECORD_DIE)
            CHECK(row.source_count > 0);
        fixture->selected = row.identity;
    }
    tb_symbol_window_destroy(result);
    CHECK(!account.used);

    return TB_SYMBOL_SUCCESS;
}


static void detail(Fixture_t *fixture)
{
    TbSymbolRecordId_t selected = fixture->selected;
    uint64_t record[] = {selected.content_id, selected.kind, selected.section_index,
                         selected.unit_offset, selected.record_offset};
    for (size_t i = 0; i < 5; ++i)
        tb_symbol_protocol_put(arguments + i * 8, record[i], 8);
    size_t bytes = tb_symbol_discovery_build_size(fixture->build);
    CHECK(bytes && bytes <= sizeof(arguments) - 40);
    CHECK(tb_symbol_discovery_build_encode(fixture->build, arguments + 40, bytes));
    TbSymbolWorkIdentity_t request = submit(fixture, TB_SYMBOL_OPERATION_DISCOVERY_DETAILS, bytes + 40);
    wait_for(fixture, request.request, true);
    if (fixture->outcomes[request.request] != TB_SYMBOL_SUCCESS)
        fprintf(stderr, "detail outcome %u diagnostics %u\n", fixture->outcomes[request.request],
                fixture->details[request.request]);
    CHECK(fixture->outcomes[request.request] == TB_SYMBOL_SUCCESS);
    TbSymbolMatchText_t packet = {
        .data  = payload,
        .bytes = fixture->length
    };
    TbSymbolDetailView_t view;
    size_t offset;
    CHECK(tb_symbol_detail_header(packet, &view, &offset));
    CHECK(tb_symbol_record_equal(&view.record, &selected));
    CHECK(view.capture.context == fixture->build.capture.context);
    CHECK(view.fields[0].bytes && (view.flags & TB_SYMBOL_DETAIL_NAME_PRESENT));

    size_t saved_offset = offset;
    uint64_t saved_length = tb_symbol_protocol_get(payload + 184, 8);
    tb_symbol_protocol_put(payload + 184, UINT64_MAX, 8);
    CHECK(!tb_symbol_detail_header(packet, &view, &offset) && offset == saved_offset);
    CHECK(tb_symbol_record_equal(&view.record, &selected));
    tb_symbol_protocol_put(payload + 184, saved_length, 8);
    CHECK(!tb_symbol_detail_header((TbSymbolMatchText_t) {
        .data  = payload,
        .bytes = TB_SYMBOL_DETAIL_HEADER - 1
    }, &view, &offset) && offset == saved_offset);

    if (view.record.kind == TB_SYMBOL_RECORD_DIE) {
        CHECK(view.sources);
        if (view.kind == TB_SYMBOL_ENTITY_FUNCTION)
            CHECK(view.flags & TB_SYMBOL_DETAIL_SIGNATURE_PRESENT);
    }
    TbSymbolPreparedLocation_t compiled_source = {0};
    char compiled_path[4096];
    for (size_t i = 0; i < view.sources; ++i) {
        TbSymbolDetailSource_t source;
        size_t begin = offset;
        uint64_t path_bytes = tb_symbol_protocol_get(payload + begin + 80, 8);
        tb_symbol_protocol_put(payload + begin + 80, UINT64_MAX, 8);
        CHECK(!tb_symbol_detail_source(packet, &offset, &source) && offset == begin);
        tb_symbol_protocol_put(payload + begin + 80, path_bytes, 8);
        CHECK(tb_symbol_detail_source(packet, &offset, &source));
        CHECK(source.owner.content_id == selected.content_id && source.path.bytes && source.has_line);
        if (!compiled_source.path && !source.partial && source.path.bytes < sizeof(compiled_path)) {
            memcpy(compiled_path, source.path.data, source.path.bytes);
            compiled_path[source.path.bytes] = 0;
            compiled_source = (TbSymbolPreparedLocation_t) {
                .record            = selected,
                .source_record     = source.owner,
                .kind              = TB_SYMBOL_PREPARE_RECORDED_SOURCE,
                .line              = source.line,
                .source_derivation = source.derivation,
                .path              = compiled_path
            };
        }
    }
    for (size_t i = 0; i < view.relationships; ++i) {
        TbSymbolDetailRelation_t relation;
        size_t begin = offset;
        uint64_t kind = tb_symbol_protocol_get(payload + begin + 80, 8);
        tb_symbol_protocol_put(payload + begin + 80, UINT64_MAX, 8);
        CHECK(!tb_symbol_detail_relation(packet, &offset, &relation) && offset == begin);
        tb_symbol_protocol_put(payload + begin + 80, kind, 8);
        CHECK(tb_symbol_detail_relation(packet, &offset, &relation));
        CHECK(relation.source.content_id == selected.content_id);
    }
    for (size_t i = 0; i < view.inline_instances; ++i) {
        TbSymbolDetailInline_t instance;
        size_t begin = offset;
        uint64_t available = tb_symbol_protocol_get(payload + begin + 168, 8);
        tb_symbol_protocol_put(payload + begin + 168, 2, 8);
        CHECK(!tb_symbol_detail_inline(packet, &offset, &instance) && offset == begin);
        tb_symbol_protocol_put(payload + begin + 168, available, 8);
        CHECK(tb_symbol_detail_inline(packet, &offset, &instance));
        CHECK(instance.record.content_id == selected.content_id);
    }
    CHECK(offset == packet.bytes);
    if (compiled_source.path) {
        unsigned char *encoded_recipe = malloc(bytes);
        CHECK(encoded_recipe && tb_symbol_discovery_build_encode(fixture->build, encoded_recipe, bytes));
        TbSymbolSourceLocationsEnvelope_t envelope = {
            .source   = compiled_source,
            .line     = compiled_source.line,
            .capacity = TB_SYMBOL_SOURCE_COMPILED_LIMIT,
            .recipe = {
                .data  = encoded_recipe,
                .bytes = bytes
            }
        };
        size_t request_bytes = tb_symbol_source_request_size(envelope);
        CHECK(request_bytes && request_bytes <= sizeof(arguments));
        CHECK(tb_symbol_source_request_encode(envelope, arguments, request_bytes));
        request = submit(fixture, TB_SYMBOL_OPERATION_SOURCE_LOCATIONS, request_bytes);
        wait_for(fixture, request.request, true);
        CHECK(fixture->outcomes[request.request] == TB_SYMBOL_SUCCESS ||
            fixture->outcomes[request.request] == TB_SYMBOL_UNSUPPORTED);
        if (fixture->outcomes[request.request] == TB_SYMBOL_SUCCESS) {
            TbSymbolCompiledLocation_t rows[TB_SYMBOL_SOURCE_COMPILED_LIMIT];
            TbSymbolSourceLocationsView_t compiled;
            CHECK(tb_symbol_source_result_decode((TbSymbolMatchText_t) {
                .data  = payload,
                .bytes = fixture->length
            }, rows, TB_SYMBOL_SOURCE_COMPILED_LIMIT, &compiled));
            CHECK(compiled.count && compiled.line >= envelope.line &&
                tb_symbol_record_equal(&compiled.source.record, &selected) &&
                tb_symbol_record_equal(&compiled.source.source_record, &compiled_source.source_record) &&
                strcmp(compiled.source.path, compiled_path) == 0);
            ++fixture->compiled_sets;
        }
        compiled_path[0] = compiled_path[0] == '/' ? 'x' : '/';
        CHECK(tb_symbol_source_request_encode(envelope, arguments, request_bytes));
        request = submit(fixture, TB_SYMBOL_OPERATION_SOURCE_LOCATIONS, request_bytes);
        wait_for(fixture, request.request, true);
        CHECK(fixture->outcomes[request.request] == TB_SYMBOL_UNSUPPORTED);
        free(encoded_recipe);
    }
}


static void drop(Fixture_t *fixture, uint64_t handle)
{
    memcpy(arguments, "TBDD\0\0\0\1", 8);
    tb_symbol_protocol_put(arguments + 8, tb_symbol_helper_process_generation(fixture->helper), 8);
    tb_symbol_protocol_put(arguments + 16, handle, 8);
    TbSymbolWorkIdentity_t request = submit(fixture, TB_SYMBOL_OPERATION_DISCOVERY_DROP, 24);
    wait_for(fixture, request.request, true);
    CHECK(fixture->outcomes[request.request] == TB_SYMBOL_SUCCESS);
}


static void core_retirement(Fixture_t *fixture)
{
    size_t bytes = tb_symbol_discovery_build_size(fixture->build);
    CHECK(tb_symbol_discovery_build_encode(fixture->build, arguments, bytes));
    unsigned checkpoints[] = {1, 10, 1000};
    for (size_t test = 0; test < 4; ++test) {
        TbSymbolBudget_t account;
        CHECK(tb_symbol_budget_init(&account, 64 * 1024 * 1024));
        TbSymbolDiscovery_t *owner = tb_symbol_discovery_create(&account, (TbSymbolDiscoveryConfig_t) {
            .entries            = 2,
            .process_generation = 101
        });
        CHECK(owner);
        size_t baseline = account.used;
        TbSymbolDiscoveryWork_t *work = tb_symbol_discovery_work_create(owner,
            TB_SYMBOL_OPERATION_DISCOVERY_BUILD, arguments, bytes);
        CHECK(work);
        TbSymbolWorkResult_t result = {0};
        unsigned step = 0;
        while (result.outcome == TB_SYMBOL_PENDING && (test == 3 || step < checkpoints[test])) {
            result = tb_symbol_discovery_work_step(work, 2048);
            CHECK(++step < 5000000);
        }
        if (test == 3)
            CHECK(result.outcome == TB_SYMBOL_SUCCESS);
        while (!tb_symbol_discovery_work_discard(work)) {}
        if (test == 3) {
            CHECK(account.used > baseline);
            TbSymbolDiscoveryWindow_t query = {
                .handle             = 1,
                .process_generation = 101,
                .query = {
                    .request    = 1,
                    .consumer   = 2,
                    .revision   = 3,
                    .generation = 4
                },
                .kinds      = 3,
                .roles      = 1,
                .provenance = 1,
                .origins    = 3
            };
            unsigned char window_bytes[TB_SYMBOL_DISCOVERY_WINDOW_BYTES];
            CHECK(tb_symbol_discovery_window_encode(query, window_bytes, sizeof(window_bytes)));
            TbSymbolDiscoveryWork_t *window = tb_symbol_discovery_work_create(owner,
                TB_SYMBOL_OPERATION_DISCOVERY_QUERY, window_bytes, sizeof(window_bytes));
            CHECK(window && tb_symbol_discovery_work_step(window, 2048).outcome == TB_SYMBOL_PENDING);
            unsigned char drop_bytes[24];
            memcpy(drop_bytes, "TBDD\0\0\0\1", 8);
            tb_symbol_protocol_put(drop_bytes + 8, 101, 8);
            tb_symbol_protocol_put(drop_bytes + 16, 1, 8);
            TbSymbolDiscoveryWork_t *drop = tb_symbol_discovery_work_create(owner,
                TB_SYMBOL_OPERATION_DISCOVERY_DROP, drop_bytes, sizeof(drop_bytes));
            CHECK(drop && tb_symbol_discovery_work_step(drop, 2048).outcome == TB_SYMBOL_SUCCESS);
            while (!tb_symbol_discovery_work_discard(drop)) {}
            CHECK(account.used > baseline);
            TbSymbolDiscoveryUsage_t pinned;
            CHECK(tb_symbol_discovery_usage(owner, 101, &pinned));
            CHECK(pinned.entries == 1 && !pinned.lookup_entries && !pinned.lookup_index_bytes);
            CHECK(pinned.decoder_used == account.used && pinned.decoder_peak == account.peak);
            CHECK(!tb_symbol_discovery_usage(owner, 102, &pinned) && pinned.generation == 101);
            TbSymbolDiscoveryWork_t *late = tb_symbol_discovery_work_create(owner,
                TB_SYMBOL_OPERATION_DISCOVERY_QUERY, window_bytes, sizeof(window_bytes));
            CHECK(late && tb_symbol_discovery_work_step(late, 2048).outcome == TB_SYMBOL_STALE);
            while (!tb_symbol_discovery_work_discard(late)) {}
            TbSymbolWorkResult_t query_result;
            do {
                query_result = tb_symbol_discovery_work_step(window, 2048);
            } while (query_result.outcome == TB_SYMBOL_PENDING);
            CHECK(query_result.outcome == TB_SYMBOL_SUCCESS);
            while (!tb_symbol_discovery_work_discard(window)) {}
            CHECK(account.used == baseline);
            printf("standalone build service calls=%u; "
                   "dropped index remained pinned through window retirement\n",
                   step);
        }
        while (!tb_symbol_discovery_discard(owner)) {}
        CHECK(!account.used);
    }
}


static void run(const char *executable, const char *path, bool extended)
{
    Fixture_t fixture = {0};
    frozen(&fixture, path);
    recipe(&fixture, path);
    if (extended)
        core_retirement(&fixture);
    start(&fixture, executable);
    uint64_t records = build(&fixture, true);
    usage(&fixture, 1);
    uint64_t total = 0;
    CHECK(window(&fixture, 1, "", NULL, &total) == TB_SYMBOL_SUCCESS && total > 0 && total <= records);
    detail(&fixture);
    if (extended) {
        CHECK(window(&fixture, 1, "method", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);
        detail(&fixture);
        CHECK(fixture.compiled_sets);
        fixture.committed_query = 1234;
        CHECK(window(&fixture, 1, "duplicate_counter", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);
        CHECK(window(&fixture, 1, "duplicate_counter", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);
        fixture.committed_query = 0;
        CHECK(window(&fixture, 1, "DUPLICATE_COUNTER", NULL, &total) == TB_SYMBOL_SUCCESS && total == 0);
        fixture.fold_names = true;
        CHECK(window(&fixture, 1, "DUPLICATE_COUNTER", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);
        fixture.fold_names = false;
        CHECK(window(&fixture, 1, "duplicate_counter", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);
        CHECK(window(&fixture, 1, "duplicate_counter", "left", &total) == TB_SYMBOL_SUCCESS && total == 1);
        fixture.build.handle = 2;
        fixture.build.provenance = TB_SYMBOL_SEARCH_SYMTAB | TB_SYMBOL_SEARCH_DYNSYM;
        fixture.build.selection_count = 0;
        fixture.build.association_count = 0;
        (void)build(&fixture, false);
        CHECK(window(&fixture, 2, "", NULL, &total) == TB_SYMBOL_SUCCESS && total);
        detail(&fixture);
        fixture.build.handle = 3;
        size_t bytes = tb_symbol_discovery_build_size(fixture.build);
        CHECK(tb_symbol_discovery_build_encode(fixture.build, arguments, bytes));
        TbSymbolWorkIdentity_t request = submit(&fixture, TB_SYMBOL_OPERATION_DISCOVERY_BUILD, bytes);
        wait_for(&fixture, request.request, true);
        CHECK(fixture.outcomes[request.request] == TB_SYMBOL_RESOURCE_FAILURE);
        drop(&fixture, 2);
        CHECK(window(&fixture, 2, "", NULL, &total) == TB_SYMBOL_STALE);
        fixture.build.temporary_bytes = 1;
        CHECK(tb_symbol_discovery_build_encode(fixture.build, arguments, bytes));
        request = submit(&fixture, TB_SYMBOL_OPERATION_DISCOVERY_BUILD, bytes);
        wait_for(&fixture, request.request, true);
        CHECK(fixture.outcomes[request.request] == TB_SYMBOL_RESOURCE_FAILURE);
        CHECK(window(&fixture, 1, "duplicate_counter", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);

        fixture.build.handle = 4;
        fixture.build.temporary_bytes = 16 * 1024 * 1024;
        CHECK(tb_symbol_discovery_build_encode(fixture.build, arguments, bytes));
        arguments[7] = 2;
        request = submit(&fixture, TB_SYMBOL_OPERATION_DISCOVERY_BUILD, bytes);
        wait_for(&fixture, request.request, true);
        CHECK(fixture.outcomes[request.request] == TB_SYMBOL_UNSUPPORTED);
        CHECK(fixture.details[request.request] & TB_SYMBOL_DETAIL_DISCOVERY);
        CHECK(window(&fixture, 1, "duplicate_counter", NULL, &total) == TB_SYMBOL_SUCCESS && total == 2);
    }
    uint64_t generation = tb_symbol_helper_process_generation(fixture.helper);
    stop(&fixture);
    start(&fixture, executable);
    CHECK(tb_symbol_helper_process_generation(fixture.helper) > generation);
    CHECK(window(&fixture, 1, "", NULL, &total) == TB_SYMBOL_STALE);
    fixture.build.handle = 1;
    (void)build(&fixture, false);
    fixture.query_generation = generation;
    CHECK(window(&fixture, 1, "", NULL, &total) == TB_SYMBOL_STALE);
    memcpy(arguments, "TBDD\0\0\0\1", 8);
    tb_symbol_protocol_put(arguments + 8, generation, 8);
    tb_symbol_protocol_put(arguments + 16, 1, 8);
    TbSymbolWorkIdentity_t stale_drop = submit(&fixture, TB_SYMBOL_OPERATION_DISCOVERY_DROP, 24);
    wait_for(&fixture, stale_drop.request, true);
    CHECK(fixture.outcomes[stale_drop.request] == TB_SYMBOL_STALE);
    fixture.query_generation = 0;
    CHECK(window(&fixture, 1, "", NULL, &total) == TB_SYMBOL_SUCCESS && total > 0);
    drop(&fixture, 1);
    usage(&fixture, 0);
    stop(&fixture);
    CHECK(tb_symbol_helper_destroy(fixture.helper));
    CHECK(tb_symbol_storage_unlink(fixture.storage, 1, &fixture.backing.key));
    CHECK(tb_symbol_storage_remove(fixture.storage));
    tb_symbol_storage_destroy(fixture.storage);
    CHECK(!fixture.storage_account.used);
}


static void disabled(const char *executable)
{
    Fixture_t fixture = {0};
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    config.decoder_bytes = 0;
    config.discovery_entries = 1;
    CHECK(!tb_symbol_helper_config_valid(&config));
    config.decoder_bytes = 1024 * 1024;
    config.checkpoint_bytes = 64;
    CHECK(!tb_symbol_helper_config_valid(&config));
    config.checkpoint_bytes = 2048;
    config.checkpoint_steps = 255;
    CHECK(!tb_symbol_helper_config_valid(&config));
    config.checkpoint_steps = 256;
    CHECK(tb_symbol_helper_config_valid(&config));
    tb_symbol_helper_defaults(&config);
    config.decoder_bytes = 0;
    config.discovery_entries = 0;
    fixture.helper = tb_symbol_helper_create(&config, NULL);
    CHECK(fixture.helper);
    start(&fixture, executable);
    fixture.build = (TbSymbolDiscoveryBuild_t) {
        .handle = 1,
        .capture = {
            .context          = 1,
            .revision         = 1,
            .content          = 1,
            .content_revision = 1,
            .slot             = 1,
            .backing = {
                .bytes = 64
            }
        },
        .root            = "/this-path-must-not-be-opened",
        .origin          = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .provenance      = TB_SYMBOL_SEARCH_SYMTAB,
        .entry_limit     = 1,
        .index_bytes     = 65536,
        .temporary_bytes = 65536
    };
    size_t bytes = tb_symbol_discovery_build_size(fixture.build);
    CHECK(bytes && tb_symbol_discovery_build_encode(fixture.build, arguments, bytes));
    TbSymbolWorkIdentity_t request = submit(&fixture, TB_SYMBOL_OPERATION_DISCOVERY_BUILD, bytes);
    wait_for(&fixture, request.request, true);
    CHECK(fixture.outcomes[request.request] == TB_SYMBOL_UNSUPPORTED);
    CHECK(tb_symbol_helper_state(fixture.helper) == TB_SYMBOL_HELPER_READY);
    stop(&fixture);
    CHECK(tb_symbol_helper_destroy(fixture.helper));
}


int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--symbol-worker") == 0)
        return tb_symbol_worker_main(3);
    CHECK(argc == 4);
    disabled(argv[0]);
    for (int i = 1; i < argc; ++i)
        run(argv[0], argv[i], i == 2);
    puts("PASS supervised native discovery, shared interests, windows, cache limits, release and restart");

    return 0;
}
