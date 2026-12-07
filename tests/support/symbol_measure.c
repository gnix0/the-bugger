#include "symbol/policy.h"
#include "symbol/helper.h"
#include "symbol/protocol.h"
#include "symbol/worker.h"
#include "../support/check.h"

#include <fcntl.h>
#include <gelf.h>
#include <json-c/json.h>
#include <libelf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    char                           root[64];
    TbSymbolStorage_t             *storage;
    TbSymbolStorageKey_t           root_key;
    TbSymbolArtifactCapture_t      capture;
    TbSymbolDiscoveryBuild_t       build;
    TbSymbolDwarfSourceSelection_t selections[64];
    TbSymbolDwarfInfoAssociation_t associations[64];
} MeasureFile_t;

typedef struct {
    TbSymbolWorkIdentity_t identity;
    TbSymbolOutcome_e     outcome;
    unsigned char        *payload;
    size_t                bytes;
    uint64_t              admitted;
    uint64_t              completed;
    uint64_t              settled;
    uint32_t              detail;
    uint64_t              record;
    bool                  received;
    bool                  released;
    bool                  granted;
} MeasureJob_t;

typedef struct {
    TbSymbolBudget_t  frontend;
    TbSymbolBudget_t  staging;
    TbSymbolHelper_t *helper;
    MeasureFile_t     file;
    MeasureJob_t      jobs[4];
    uint64_t          sequence;
    uint64_t          pump_calls;
    uint64_t          pump_ns;
    uint64_t          pump_max_ns;
    uint64_t          decode_max_ns;
    size_t            wire_bytes;
    size_t            decoded_peak;
} Measure_t;

static uint64_t now(void)
{
    struct timespec value;
    CHECK(clock_gettime(CLOCK_MONOTONIC, &value) == 0 && value.tv_sec >= 0 && value.tv_nsec >= 0);

    return (uint64_t)value.tv_sec * UINT64_C(1000000000) + (uint64_t)value.tv_nsec;
}


static void recipe(MeasureFile_t *fixture, const char *path)
{
    CHECK(elf_version(EV_CURRENT) != EV_NONE);
    int descriptor = open(path, O_RDONLY | O_CLOEXEC);
    CHECK(descriptor >= 0);
    Elf *elf = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(elf);
    size_t names;
    CHECK(elf_getshdrstrndx(elf, &names) == 0);
    size_t   count        = 0;
    uint64_t abbreviation = UINT64_MAX;
    uint64_t strings      = UINT64_MAX;
    uint64_t line_strings = UINT64_MAX;
    uint64_t offsets      = UINT64_MAX;
    uint64_t lines        = UINT64_MAX;
    Elf_Scn *section      = NULL;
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
            CHECK(count < 64);
            fixture->selections[count++] = (TbSymbolDwarfSourceSelection_t) {
                .section_index = elf_ndxscn(section),
                .kind          = strcmp(name, ".debug_info") == 0 ?
                    TB_SYMBOL_DWARF_INFO : TB_SYMBOL_DWARF_TYPES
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
    if (count)
        CHECK(info != SIZE_MAX);
    for (size_t i = 0; i < count; ++i) {
        fixture->associations[i] = (TbSymbolDwarfInfoAssociation_t) {
            .source_scope = i,
            .info_scope   = info
        };
    }

    tb_symbol_discovery_defaults(&fixture->build);
    fixture->build.handle     = 1;
    fixture->build.capture    = fixture->capture;
    fixture->build.root_key   = fixture->root_key;
    fixture->build.root       = fixture->root;
    fixture->build.origin     = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY;
    fixture->build.provenance = TB_SYMBOL_SEARCH_DWARF;

    fixture->build.origin_path = (TbSymbolMatchText_t) {
        .data  = (const unsigned char *)path,
        .bytes = strlen(path)
    };
    fixture->build.string_section      = strings;
    fixture->build.line_string_section = line_strings;
    fixture->build.offset_section      = offsets;
    fixture->build.line_section        = lines;
    fixture->build.selections          = fixture->selections;
    fixture->build.selection_count     = count;
    fixture->build.associations        = fixture->associations;
    fixture->build.association_count   = count;
}


static MeasureJob_t *job_for(Measure_t *measure, const TbSymbolWorkIdentity_t *identity)
{
    for (size_t i = 0; i < 4; ++i) {
        MeasureJob_t *job = &measure->jobs[i];
        if (job->identity.request == identity->request) {
            CHECK(job->identity.consumer == identity->consumer && identity->revision == 1 &&
                  identity->generation == 1);
            return job;
        }
    }
    CHECK(false);

    return NULL;
}


static bool receive(void *context, const TbSymbolWorkIdentity_t *identity, TbSymbolHelperResult_t result)
{
    Measure_t    *measure = context;
    MeasureJob_t *job = job_for(measure, identity);
    CHECK(!job->received && result.length <= TB_SYMBOL_WINDOW_BYTES);
    job->outcome   = result.outcome;
    job->bytes     = result.length;
    job->detail    = result.detail;
    job->record    = result.record_index;
    job->completed = now();
    job->received  = true;
    if (result.length) {
        CHECK(tb_symbol_budget_reserve(&measure->frontend, result.length));
        job->payload = malloc(result.length);
        CHECK(job->payload);
        memcpy(job->payload, result.payload, result.length);
    }
    if (result.descriptor >= 0) {
        CHECK(result.outcome == TB_SYMBOL_SUCCESS && result.length == 56);
        int flags = fcntl(result.descriptor, F_GETFD);
        CHECK(flags >= 0 && ((unsigned)flags & (unsigned)FD_CLOEXEC) != 0);
    }

    return true;
}


static bool released(void *context, const TbSymbolWorkIdentity_t *identity, uint64_t generation)
{
    Measure_t *measure = context;
    MeasureJob_t *job = job_for(measure, identity);
    CHECK(job->received && !job->released &&
          generation == tb_symbol_helper_process_generation(measure->helper));
    job->released = true;
    job->settled  = now();

    return true;
}


static void pump(Measure_t *measure)
{
    uint64_t begin = now();
    tb_symbol_helper_pump_with_release(measure->helper, receive, released, measure);
    uint64_t elapsed = now() - begin;
    measure->pump_ns += elapsed;
    ++measure->pump_calls;
    if (elapsed > measure->pump_max_ns)
        measure->pump_max_ns = elapsed;
    for (size_t i = 0; i < 4; ++i) {
        MeasureJob_t *job = &measure->jobs[i];
        if (!job->identity.request || job->received || job->granted)
            continue;
        TbSymbolAcquireOffer_t offer;
        if (tb_symbol_helper_offer(measure->helper, job->identity, &offer)) {
            CHECK(offer.bytes <= UINT64_C(256) * 1024 * 1024);
            CHECK(tb_symbol_helper_grant(measure->helper, job->identity, offer.bytes));
            job->granted = true;
        }
    }
    struct pollfd descriptors[2];
    size_t count = tb_symbol_helper_pollfds(measure->helper, descriptors);
    CHECK(poll(descriptors, (nfds_t)count, tb_symbol_helper_timeout(measure->helper, 1)) >= 0);
}


static void start(Measure_t *measure, const char *executable)
{
    CHECK(tb_symbol_helper_start(measure->helper, executable));
    uint64_t deadline = now() + UINT64_C(10000000000);
    while (tb_symbol_helper_state(measure->helper) == TB_SYMBOL_HELPER_STARTING && now() < deadline)
        pump(measure);
    CHECK(tb_symbol_helper_state(measure->helper) == TB_SYMBOL_HELPER_READY);
}


static void stop(Measure_t *measure)
{
    tb_symbol_helper_close(measure->helper);
    uint64_t deadline = now() + UINT64_C(10000000000);
    while (tb_symbol_helper_state(measure->helper) != TB_SYMBOL_HELPER_IDLE && now() < deadline)
        pump(measure);
    CHECK(tb_symbol_helper_state(measure->helper) == TB_SYMBOL_HELPER_IDLE);
}


static void clear(Measure_t *measure, size_t ordinal)
{
    MeasureJob_t *job = &measure->jobs[ordinal];
    CHECK(!job->identity.request || job->released);
    free(job->payload);
    if (job->bytes)
        CHECK(tb_symbol_budget_release(&measure->frontend, job->bytes));
    *job = (MeasureJob_t) {0};
}


static void submit(Measure_t *measure, MeasureJob_t *job, uint32_t operation,
                   const void *data, size_t bytes)
{
    size_t ordinal = (size_t)(job - measure->jobs);
    CHECK(ordinal < 4);
    clear(measure, ordinal);

    job->identity = (TbSymbolWorkIdentity_t) {
        .request    = ++measure->sequence,
        .consumer   = ordinal + 1,
        .revision   = 1,
        .generation = 1
    };
    job->admitted = now();
    CHECK(tb_symbol_helper_submit(measure->helper, &(TbSymbolHelperRequest_t) {
        .identity  = job->identity,
        .operation = operation,
        .priority  = operation == TB_SYMBOL_OPERATION_DISCOVERY_BUILD ||
            operation == TB_SYMBOL_OPERATION_ACQUIRE ? TB_SYMBOL_CONSTRUCTION : TB_SYMBOL_INTERACTIVE,
        .heavy     = operation != TB_SYMBOL_OPERATION_DISCOVERY_DROP &&
            operation != TB_SYMBOL_OPERATION_DISCOVERY_USAGE,
        .arguments = data,
        .length    = bytes
    }) == TB_SYMBOL_ADMITTED);
}


static void wait_for(Measure_t *measure, size_t ordinal)
{
    uint64_t deadline = now() + UINT64_C(150000000000);
    while (!measure->jobs[ordinal].released && now() < deadline)
        pump(measure);
    CHECK(measure->jobs[ordinal].released);
}


static void value(struct json_object *report, const char *name, uint64_t number)
{
    struct json_object *field = json_object_new_uint64(number);
    CHECK(field);
    CHECK(json_object_object_add(report, name, field) == 0);
}


static void timing(struct json_object *report, const char *name, const MeasureJob_t *job)
{
    CHECK(job->settled >= job->admitted);
    value(report, name, job->settled - job->admitted);
}


static void usage(Measure_t *measure, struct json_object *report, const char *name)
{
    if (tb_symbol_helper_state(measure->helper) != TB_SYMBOL_HELPER_READY) {
        CHECK(json_object_object_add(report, name, NULL) == 0);
        return;
    }

    unsigned char arguments[8];
    tb_symbol_protocol_put(arguments, tb_symbol_helper_process_generation(measure->helper), 8);
    submit(measure, &measure->jobs[3], TB_SYMBOL_OPERATION_DISCOVERY_USAGE, arguments, sizeof(arguments));
    wait_for(measure, 3);
    MeasureJob_t *job = &measure->jobs[3];
    const unsigned char magic[] = {0x54, 0x42, 0x44, 0x4d, 0, 0, 0, 1};
    CHECK(job->outcome == TB_SYMBOL_SUCCESS && job->bytes == 88 &&
          memcmp(job->payload, magic, sizeof(magic)) == 0);
    struct json_object *sample = json_object_new_object();
    CHECK(sample);
    const char *fields[] = {
        "generation", "decoder_limit", "decoder_used", "decoder_peak", "cache_entries",
        "lookup_entries", "lookup_index_bytes", "worker_ipc_limit", "worker_ipc_used", "worker_ipc_peak"
    };
    for (size_t i = 0; i < 10; ++i)
        value(sample, fields[i], tb_symbol_protocol_get(job->payload + 8 + i * 8, 8));
    CHECK(json_object_object_add(report, name, sample) == 0);
    clear(measure, 3);
}


static void acquire(Measure_t *measure, uint64_t slot, const char *path, size_t ordinal)
{
    size_t origin_bytes = strlen(path);
    size_t root_bytes   = strlen(measure->file.root);
    CHECK(origin_bytes < UINT32_MAX && root_bytes < UINT32_MAX);
    ++origin_bytes;
    ++root_bytes;
    size_t ceiling = TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_REQUEST_BYTES;
    CHECK(origin_bytes <= ceiling - 40 && root_bytes <= ceiling - 40 - origin_bytes);

    size_t bytes = 40 + origin_bytes + root_bytes;
    unsigned char *arguments = calloc(1, bytes);
    CHECK(arguments);
    tb_symbol_protocol_put(arguments, UINT64_C(256) * 1024 * 1024, 8);
    tb_symbol_protocol_put(arguments + 8, slot, 8);
    tb_symbol_protocol_put(arguments + 16, measure->file.root_key.device, 8);
    tb_symbol_protocol_put(arguments + 24, measure->file.root_key.inode, 8);
    tb_symbol_protocol_put(arguments + 32, origin_bytes, 4);
    tb_symbol_protocol_put(arguments + 36, root_bytes, 4);
    memcpy(arguments + 40, path, origin_bytes - 1);
    arguments[40 + origin_bytes - 1] = 0;
    memcpy(arguments + 40 + origin_bytes, measure->file.root, root_bytes);
    submit(measure, &measure->jobs[ordinal], TB_SYMBOL_OPERATION_ACQUIRE, arguments, bytes);
    free(arguments);
}


static void remove_slot(Measure_t *measure, uint64_t slot)
{

    TbSymbolStorageInfo_t backing;
    CHECK(tb_symbol_storage_info(measure->file.storage, slot, &backing));
    CHECK(tb_symbol_storage_unlink(measure->file.storage, slot, &backing.key));
}


static void build(Measure_t *measure, uint64_t handle)
{
    measure->file.build.handle = handle;
    size_t bytes = tb_symbol_discovery_build_size(measure->file.build);
    CHECK(bytes > 0);
    unsigned char *arguments = malloc(bytes);
    CHECK(arguments && tb_symbol_discovery_build_encode(measure->file.build, arguments, bytes));
    submit(measure, &measure->jobs[0], TB_SYMBOL_OPERATION_DISCOVERY_BUILD, arguments, bytes);
    free(arguments);
}


static TbSymbolWindow_t *window(Measure_t *measure, uint64_t handle, uint64_t begin,
                                struct json_object *report, const char *label)
{
    TbSymbolDiscoveryWindow_t query = {
        .handle             = handle,
        .process_generation = tb_symbol_helper_process_generation(measure->helper),
        .query = {
            .request    = 1,
            .consumer   = 2,
            .revision   = 1,
            .generation = 1
        },
        .begin      = begin,
        .kinds      = (uint32_t)TB_SYMBOL_SEARCH_FUNCTION | (uint32_t)TB_SYMBOL_SEARCH_DATA,
        .roles      = TB_SYMBOL_SEARCH_DEFINITION,
        .provenance = measure->file.build.provenance,
        .origins    = TB_SYMBOL_SEARCH_PRIMARY
    };
    unsigned char arguments[TB_SYMBOL_DISCOVERY_WINDOW_BYTES];
    CHECK(tb_symbol_discovery_window_encode(query, arguments, sizeof(arguments)));
    submit(measure, &measure->jobs[1], TB_SYMBOL_OPERATION_DISCOVERY_QUERY, arguments, sizeof(arguments));
    wait_for(measure, 1);
    MeasureJob_t *job = &measure->jobs[1];
    timing(report, label, job);
    CHECK(job->outcome == TB_SYMBOL_SUCCESS);
    if (job->bytes > measure->wire_bytes)
        measure->wire_bytes = job->bytes;
    TbSymbolWindow_t *result = tb_symbol_window_decode(job->payload, job->bytes, &measure->frontend);
    CHECK(result);
    TbSymbolOutcome_e outcome;
    do {
        uint64_t before = now();
        outcome = tb_symbol_window_step(result);
        uint64_t elapsed = now() - before;
        if (elapsed > measure->decode_max_ns)
            measure->decode_max_ns = elapsed;
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolWindowView_t view;
    CHECK(tb_symbol_window_view(result, &view));
    value(report, "matches", view.cursor.total);
    if (measure->frontend.used > measure->decoded_peak)
        measure->decoded_peak = measure->frontend.used;
    clear(measure, 1);

    return result;
}


static void drop(Measure_t *measure, uint64_t handle)
{
    unsigned char arguments[24] = {0x54, 0x42, 0x44, 0x44, 0, 0, 0, 1};
    tb_symbol_protocol_put(arguments + 8, tb_symbol_helper_process_generation(measure->helper), 8);
    tb_symbol_protocol_put(arguments + 16, handle, 8);
    submit(measure, &measure->jobs[0], TB_SYMBOL_OPERATION_DISCOVERY_DROP, arguments, sizeof(arguments));
    wait_for(measure, 0);
    CHECK(measure->jobs[0].outcome == TB_SYMBOL_SUCCESS);
    clear(measure, 0);
}


int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--symbol-worker") == 0)
        return tb_symbol_worker_main(3);
    if (argc < 2 || argc > 4 || (argc >= 3 && strcmp(argv[2], "elf") != 0 &&
                               strcmp(argv[2], "dwarf") != 0)) {
        fprintf(stderr, "Usage: %s ARTIFACT [dwarf|elf [1..32 copies]]\n", argv[0]);
        return 2;
    }
    bool elf = argc >= 3 && strcmp(argv[2], "elf") == 0;
    unsigned copies = 1;
    if (argc == 4) {
        copies = 0;
        for (const char *text = argv[3]; *text; ++text) {
            if (*text < '0' || *text > '9' || copies > 32) {
                fprintf(stderr, "Copy count must be a decimal integer from 1 through 32.\n");
                return 2;
            }
            copies = copies * 10 + (unsigned)(*text - '0');
        }
        if (!copies || copies > 32) {
            fprintf(stderr, "Copy count must be from 1 through 32.\n");
            return 2;
        }
    }

    Measure_t measure = { .sequence = 1 };
    CHECK(tb_symbol_budget_init(&measure.frontend, (size_t)128 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&measure.staging, (size_t)1024 * 1024));
    CHECK(snprintf(measure.file.root, sizeof(measure.file.root), "/tmp/tb-symbol-measure-XXXXXX") > 0);
    CHECK(mkdtemp(measure.file.root) && rmdir(measure.file.root) == 0);
    measure.file.storage = tb_symbol_storage_create(measure.file.root, NULL, &measure.staging);
    CHECK(measure.file.storage);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_storage_step(measure.file.storage);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS &&
          tb_symbol_storage_key(measure.file.storage, &measure.file.root_key));

    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    CHECK(tb_symbol_helper_environment(&config));
    measure.helper = tb_symbol_helper_create(&config, &measure.frontend);
    CHECK(measure.helper);
    start(&measure, argv[0]);

    struct json_object *report = json_object_new_object();
    CHECK(report);
    struct json_object *artifact = json_object_new_string(argv[1]);
    CHECK(artifact && json_object_object_add(report, "artifact", artifact) == 0);
    value(report, "profile", elf ? (uint32_t)TB_SYMBOL_SEARCH_SYMTAB | (uint32_t)TB_SYMBOL_SEARCH_DYNSYM :
          TB_SYMBOL_SEARCH_DWARF);

    acquire(&measure, 1, argv[1], 2);
    wait_for(&measure, 2);
    CHECK(measure.jobs[2].outcome == TB_SYMBOL_SUCCESS && measure.jobs[2].bytes == 56);
    timing(report, "acquire_ns", &measure.jobs[2]);

    TbSymbolStorageInfo_t backing;
    CHECK(tb_symbol_storage_info(measure.file.storage, 1, &backing));
    CHECK(tb_symbol_protocol_get(measure.jobs[2].payload, 8) == backing.bytes);
    CHECK(tb_symbol_protocol_get(measure.jobs[2].payload + 8, 8) == backing.key.device &&
          tb_symbol_protocol_get(measure.jobs[2].payload + 16, 8) == backing.key.inode);
    value(report, "artifact_bytes", backing.bytes);

    char digest[65];
    for (size_t i = 0; i < 32; ++i)
        CHECK(snprintf(digest + i * 2, 3, "%02x", (unsigned)measure.jobs[2].payload[24 + i]) == 2);
    struct json_object *digest_text = json_object_new_string(digest);
    CHECK(digest_text && json_object_object_add(report, "digest", digest_text) == 0);
    clear(&measure, 2);

    measure.file.capture = (TbSymbolArtifactCapture_t) {
        .context          = 1,
        .revision         = 1,
        .content          = 1,
        .content_revision = 1,
        .slot             = 1,
        .backing          = backing
    };

    recipe(&measure.file, argv[1]);
    if (elf) {
        measure.file.build.provenance = (uint32_t)TB_SYMBOL_SEARCH_SYMTAB | (uint32_t)TB_SYMBOL_SEARCH_DYNSYM;
        measure.file.build.selection_count = 0;
        measure.file.build.association_count = 0;
    }

    build(&measure, 1);
    wait_for(&measure, 0);
    timing(report, "cold_build_ns", &measure.jobs[0]);
    value(report, "outcome", measure.jobs[0].outcome);
    value(report, "detail", measure.jobs[0].detail);
    value(report, "record", measure.jobs[0].record);
    usage(&measure, report, "cold_usage");
    if (measure.jobs[0].outcome == TB_SYMBOL_SUCCESS) {
        TbSymbolDiscoveryReceipt_t receipt;
        CHECK(tb_symbol_discovery_receipt_decode(measure.jobs[0].payload, measure.jobs[0].bytes, &receipt));
        value(report, "records", receipt.records);
        value(report, "partial_names", receipt.dwarf.partial_names);
        value(report, "partial_sources", receipt.dwarf.partial_sources);
        value(report, "unsupported_records", receipt.dwarf.unsupported_records);
        value(report, "unsupported_units", receipt.dwarf.sources.unsupported_units);
        value(report, "unsupported_scopes", receipt.dwarf.sources.unsupported_scopes);
        clear(&measure, 0);
        TbSymbolWindow_t *first = window(&measure, 1, 0, report, "first_window_ns");
        TbSymbolWindow_t *second = window(&measure, 1, 0, report, "warm_window_ns");
        TbSymbolMatchText_t original;
        TbSymbolMatchText_t warm;
        CHECK(tb_symbol_window_payload(first, &original) && tb_symbol_window_payload(second, &warm));
        CHECK(original.bytes == warm.bytes && memcmp(original.data, warm.data, original.bytes) == 0);
        TbSymbolWindowView_t first_view;
        CHECK(tb_symbol_window_view(first, &first_view));
        tb_symbol_window_destroy(second);
        if (first_view.cursor.total > TB_SYMBOL_WINDOW_ROWS) {
            uint64_t last = ((first_view.cursor.total - 1) / TB_SYMBOL_WINDOW_ROWS) * TB_SYMBOL_WINDOW_ROWS;
            second = window(&measure, 1, last, report, "last_window_ns");
            tb_symbol_window_destroy(second);
        }
        usage(&measure, report, "warm_usage");
        for (unsigned i = 2; i <= copies; ++i) {
            build(&measure, i);
            wait_for(&measure, 0);
            CHECK(measure.jobs[0].outcome == TB_SYMBOL_SUCCESS);
            clear(&measure, 0);
        }
        value(report, "copies", copies);
        usage(&measure, report, "cache_usage");
        for (unsigned i = 1; i <= copies; ++i)
            drop(&measure, i);
        build(&measure, copies + 1);
        acquire(&measure, 2, argv[1], 2);
        wait_for(&measure, 0);
        wait_for(&measure, 2);
        CHECK(measure.jobs[0].outcome == TB_SYMBOL_SUCCESS && measure.jobs[2].outcome == TB_SYMBOL_SUCCESS);
        timing(report, "contended_build_ns", &measure.jobs[0]);
        timing(report, "contended_acquire_ns", &measure.jobs[2]);
        clear(&measure, 0);
        clear(&measure, 2);
        remove_slot(&measure, 2);
        drop(&measure, copies + 1);
        build(&measure, copies + 2);
        /* Cancel after the first service has actually been observed. */
        TbSymbolHelperTiming_t service = {0};
        do {
            pump(&measure);
            CHECK(tb_symbol_helper_timing(measure.helper, measure.jobs[0].identity.request, &service));
        } while (!service.serviced);
        uint64_t cancelled = now();
        CHECK(tb_symbol_helper_cancel(measure.helper, measure.jobs[0].identity));
        wait_for(&measure, 0);
        CHECK(measure.jobs[0].outcome == TB_SYMBOL_CANCELLED);
        value(report, "cancel_release_ns", measure.jobs[0].settled - cancelled);
        clear(&measure, 0);
        /* A cancelled build may already have adopted its cache; process restart
         * explicitly discards every disposable index before reconstruction. */
        stop(&measure);
        start(&measure, argv[0]);
        build(&measure, 1);
        wait_for(&measure, 0);
        CHECK(measure.jobs[0].outcome == TB_SYMBOL_SUCCESS);
        timing(report, "rebuild_ns", &measure.jobs[0]);
        clear(&measure, 0);
        second = window(&measure, 1, 0, report, "reconstructed_window_ns");
        CHECK(tb_symbol_window_payload(second, &warm));
        CHECK(original.bytes == warm.bytes && memcmp(original.data, warm.data, original.bytes) == 0);
        tb_symbol_window_destroy(first);
        tb_symbol_window_destroy(second);
        usage(&measure, report, "rebuild_usage");
        drop(&measure, 1);
    }

    for (size_t i = 0; i < 4; ++i)
        clear(&measure, i);

    TbSymbolHelperUsage_t parent;
    CHECK(tb_symbol_helper_usage(measure.helper, &parent));
    value(report, "parent_ipc_peak", parent.ipc_peak);
    value(report, "parent_helper_peak", parent.frontend_peak);
    value(report, "frontend_peak", measure.frontend.peak);
    value(report, "frontend_owned_at_decode_peak", measure.decoded_peak);
    value(report, "max_window_payload", measure.wire_bytes);
    value(report, "pump_calls", measure.pump_calls);
    value(report, "pump_ns", measure.pump_ns);
    value(report, "pump_max_ns", measure.pump_max_ns);
    value(report, "decode_step_max_ns", measure.decode_max_ns);

    stop(&measure);
    CHECK(tb_symbol_helper_destroy(measure.helper));
    remove_slot(&measure, 1);
    CHECK(tb_symbol_storage_remove(measure.file.storage));
    tb_symbol_storage_destroy(measure.file.storage);
    CHECK(!measure.frontend.used && !measure.staging.used);

    puts(json_object_to_json_string_ext(report, JSON_C_TO_STRING_PLAIN));
    json_object_put(report);

    return 0;
}
