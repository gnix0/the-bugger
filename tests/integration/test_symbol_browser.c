#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Explicit fixture paths. */
#include "model/symbol_browser.h"
#include "gdb/controller.h"
#include "symbol/worker.h"
#include "../support/check.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    TbSymbolBudget_t      frontend;
    TbSymbolArtifactIds_t ids;
    TbSymbolHelper_t     *helper;
    TbSymbolArtifacts_t  *artifacts;
    TbSymbolBrowser_t    *browser;
    TbSourcePreview_t    *direct;
    TbSymbolHelper_t     *direct_helper;
} Fixture_t;


static bool receive(void *context, const TbSymbolWorkIdentity_t *identity, TbSymbolHelperResult_t result)
{
    Fixture_t *fixture = context;
    if (identity->consumer == 200 && fixture->direct)
        return tb_source_preview_receive(fixture->direct, identity, result);

    return tb_symbol_browser_receive(fixture->browser, identity, result);
}


static bool released(void *context, const TbSymbolWorkIdentity_t *identity, uint64_t generation)
{
    Fixture_t *fixture = context;
    if (identity->consumer == 200 && fixture->direct)
        return tb_source_preview_released(fixture->direct, identity, generation);

    return tb_symbol_browser_released(fixture->browser, identity, generation);
}


static void pump(Fixture_t *fixture)
{
    tb_symbol_helper_pump_with_release(fixture->helper, receive, released, fixture);
    if (fixture->direct_helper)
        tb_symbol_helper_pump_with_release(fixture->direct_helper, receive, released, fixture);
    for (unsigned i = 0; i < 256; ++i) {
        (void)tb_symbol_browser_step(fixture->browser);
        if (fixture->direct)
            (void)tb_source_preview_step(fixture->direct);
    }
    struct pollfd fds[2];
    size_t        count  = tb_symbol_helper_pollfds(fixture->helper, fds);
    int           result = poll(fds, (nfds_t)count, tb_symbol_helper_timeout(fixture->helper, 1));
    CHECK(result >= 0 || errno == EINTR);
}


static uint64_t open_artifact(Fixture_t *fixture, const char *path)
{
    size_t before = tb_symbol_browser_count(fixture->browser);
    CHECK(tb_symbol_browser_open(fixture->browser, path) == TB_SYMBOL_ADMITTED);
    CHECK(tb_symbol_browser_open(fixture->browser, path) == TB_SYMBOL_BUSY);
    for (unsigned i = 0; i < 20000; ++i) {
        pump(fixture);
        TbSymbolBrowserArtifact_t artifact;
        if (tb_symbol_browser_count(fixture->browser) != before + 1)
            fprintf(stderr, "Open disappeared: %s; helper %s\n", tb_symbol_browser_status(fixture->browser),
                    tb_symbol_helper_error(fixture->helper));
        CHECK(tb_symbol_browser_count(fixture->browser) == before + 1);
        CHECK(tb_symbol_browser_artifact(fixture->browser, 0, &artifact));
        if (artifact.state == TB_SYMBOL_BROWSER_OPEN) {
            CHECK(artifact.context && artifact.bytes && artifact.outcome == TB_SYMBOL_SUCCESS);
            CHECK(!strcmp(artifact.origin, path));
            return artifact.context;
        }
        if (artifact.state != TB_SYMBOL_BROWSER_OPENING) {
            fprintf(stderr, "Open failed: state %u outcome %u errno %d: %s\n", artifact.state,
                    artifact.outcome, artifact.system_error, tb_symbol_browser_status(fixture->browser));
            CHECK(false);
        }
    }
    CHECK(false);

    return 0;
}


static TbSymbolBrowserSearch_t search_request(uint64_t context, const char *text)
{
    TbSymbolSearchRequest_t defaults;
    tb_symbol_search_defaults(&defaults);

    return (TbSymbolBrowserSearch_t) {
        .selected = context,
        .origin   = TB_SYMBOL_COMPANION_ORIGIN_ALL,
        .filters =
            {
                .kinds      = defaults.kinds,
                .roles      = defaults.roles,
                .provenance = defaults.provenance,
                .origins    = defaults.origins,
                .name =
                    {
                        .text =
                            {
                                .data  = (const unsigned char *)text,
                                .bytes = strlen(text),
                            },
                        .mode = TB_SYMBOL_MATCH_SUBSTRING,
                    },
            },
    };
}


static TbSymbolMergedView_t wait_query(Fixture_t *fixture, size_t pane)
{
    struct timespec started;
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &started));
    for (;;) {
        struct timespec now;
        CHECK(!clock_gettime(CLOCK_MONOTONIC, &now));
        /* The supervised heavy-operation contract permits 120 seconds after
         * first service and 30 seconds of queue wait, including instrumentation. */
        if (now.tv_sec - started.tv_sec > 150)
            break;
        pump(fixture);
        TbSymbolOutcome_e outcome = tb_symbol_browser_query_outcome(fixture->browser, pane);
        if (outcome == TB_SYMBOL_PENDING)
            continue;
        if (outcome != TB_SYMBOL_SUCCESS) {
            fprintf(stderr, "Search pane %zu failed: outcome %u; %s; helper %s\n", pane, outcome,
                    tb_symbol_browser_status(fixture->browser), tb_symbol_helper_error(fixture->helper));
        }
        CHECK(outcome == TB_SYMBOL_SUCCESS);
        TbSymbolMergedView_t view;
        bool                 historical;
        CHECK(tb_symbol_browser_view(fixture->browser, pane, &view, &historical) && !historical);
        return view;
    }
    fprintf(stderr, "Search pane %zu timed out: %s; helper %s\n", pane,
            tb_symbol_browser_status(fixture->browser), tb_symbol_helper_error(fixture->helper));
    CHECK(false);

    return (TbSymbolMergedView_t) {0};
}


static TbSymbolDetailView_t wait_details(Fixture_t *fixture, size_t pane)
{
    struct timespec started;
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &started));
    for (;;) {
        struct timespec now;
        CHECK(!clock_gettime(CLOCK_MONOTONIC, &now));
        CHECK(now.tv_sec - started.tv_sec < 20);
        pump(fixture);
        TbSymbolOutcome_e outcome = tb_symbol_browser_detail_outcome(fixture->browser, pane);
        if (outcome == TB_SYMBOL_PENDING)
            continue;
        if (outcome != TB_SYMBOL_SUCCESS)
            fprintf(stderr, "Details pane %zu: outcome %u\n", pane, outcome);
        CHECK(outcome == TB_SYMBOL_SUCCESS);
        TbSymbolDetailView_t view;
        bool                 historical;
        CHECK(tb_symbol_browser_detail_view(fixture->browser, pane, &view, &historical) && !historical);
        return view;
    }
}


static TbSourcePreviewView_t wait_source(Fixture_t *fixture, size_t pane)
{
    struct timespec started;
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &started));
    for (;;) {
        struct timespec now;
        CHECK(!clock_gettime(CLOCK_MONOTONIC, &now));
        CHECK(now.tv_sec - started.tv_sec < 20);
        pump(fixture);
        TbSymbolOutcome_e outcome = tb_symbol_browser_source_outcome(fixture->browser, pane);
        if (outcome == TB_SYMBOL_PENDING)
            continue;
        if (outcome != TB_SYMBOL_SUCCESS)
            fprintf(stderr, "Source pane %zu: outcome %u: %s\n", pane, outcome,
                    tb_symbol_browser_source_error(fixture->browser, pane));
        CHECK(outcome == TB_SYMBOL_SUCCESS);
        TbSourcePreviewView_t view;
        CHECK(tb_symbol_browser_source_view(fixture->browser, pane, &view) && !view.historical);
        return view;
    }
}


static TbSymbolPreparedFact_t *wait_prepared(Fixture_t *fixture, size_t pane)
{
    uint64_t deadline = tb_gdb_now_ms() + 20000;
    while (tb_gdb_now_ms() < deadline) {
        pump(fixture);
        TbSymbolOutcome_e outcome = tb_symbol_browser_prepare_outcome(fixture->browser, pane);
        if (outcome == TB_SYMBOL_PENDING)
            continue;
        if (outcome != TB_SYMBOL_SUCCESS)
            fprintf(stderr, "Preparation pane %zu failed: %u; helper %s\n", pane, outcome,
                    tb_symbol_helper_error(fixture->helper));
        CHECK(outcome == TB_SYMBOL_SUCCESS);
        TbSymbolPreparedFact_t *fact = tb_symbol_browser_prepared(fixture->browser, pane);
        CHECK(fact);
        return fact;
    }
    fprintf(stderr, "Preparation timed out: helper %u, %zu jobs: %s\n",
            tb_symbol_helper_state(fixture->helper), tb_symbol_helper_jobs(fixture->helper),
            tb_symbol_helper_error(fixture->helper));
    CHECK(false);
    return NULL;
}


static void source_cleaned(Fixture_t *fixture, size_t pane)
{
    struct timespec started;
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &started));
    while (tb_symbol_browser_source_busy(fixture->browser, pane)) {
        struct timespec now;
        CHECK(!clock_gettime(CLOCK_MONOTONIC, &now) && now.tv_sec - started.tv_sec < 20);
        pump(fixture);
    }
}


static void source_edges(Fixture_t *fixture)
{
    char path[]     = "/tmp/tb-symbol-source-XXXXXX";
    int  descriptor = mkstemp(path);
    CHECK(descriptor >= 0);
    static const unsigned char raw[] = {'a', 0, '\t', 'z', '\n', 'l', 'a', 's', 't'};
    CHECK(write(descriptor, raw, sizeof(raw)) == (ssize_t)sizeof(raw));
    CHECK(!close(descriptor));
    source_cleaned(fixture, 3);
    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   path, 3) == TB_SYMBOL_SUCCESS);
    puts("Checking binary source");
    TbSourcePreviewView_t view = wait_source(fixture, 3);
    CHECK(view.raw.bytes == sizeof(raw) && view.lines == 2 && view.columns == 9);
    CHECK(!memcmp(view.raw.data, raw, sizeof(raw)));
    TbSymbolMatchText_t line;
    CHECK(tb_symbol_browser_source_text(fixture->browser,
                                        (TbSymbolBrowserPosition_t) {
                                            .pane = 3,
                                            .item = 0,
                                        },
                                        &line));
    CHECK(line.bytes == strlen("a\\x00   z") && !strcmp((const char *)line.data, "a\\x00   z"));
    source_cleaned(fixture, 3);
    descriptor = open(path, O_WRONLY | O_TRUNC);
    CHECK(descriptor >= 0 && !close(descriptor));
    /* Origin mutation never changes previously published bytes. */
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &view) && view.raw.bytes == sizeof(raw));
    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   path, 3) == TB_SYMBOL_SUCCESS);
    puts("Checking empty source");
    view = wait_source(fixture, 3);
    CHECK(view.raw.complete && !view.raw.bytes && !view.lines && !view.columns);
    source_cleaned(fixture, 3);

    descriptor = open(path, O_WRONLY | O_TRUNC);
    CHECK(descriptor >= 0);
    unsigned char block[4096];
    memset(block, 'x', sizeof(block));
    for (unsigned i = 0; i < 257; ++i)
        CHECK(write(descriptor, block, sizeof(block)) == (ssize_t)sizeof(block));
    CHECK(!close(descriptor));
    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   path, 3) == TB_SYMBOL_SUCCESS);
    puts("Checking clipped long source");
    view = wait_source(fixture, 3);
    CHECK(!view.raw.complete && view.raw.bytes == 1024 * 1024 && view.lines == 1 &&
          view.columns == 1024 * 1024 && view.correspondence == TB_SYMBOL_SOURCE_CHECK_RECORDED);
    CHECK(tb_symbol_browser_source_text(fixture->browser,
                                        (TbSymbolBrowserPosition_t) {
                                            .pane = 3,
                                            .item = 0,
                                        },
                                        &line));
    CHECK(line.bytes == 1024 * 1024 && line.data[line.bytes - 1] == 'x' && !line.data[line.bytes]);
    source_cleaned(fixture, 3);

    descriptor = open(path, O_WRONLY | O_TRUNC);
    CHECK(descriptor >= 0);
    memset(block, '\n', sizeof(block));
    for (unsigned i = 0; i < 9; ++i)
        CHECK(write(descriptor, block, sizeof(block)) == (ssize_t)sizeof(block));
    CHECK(!close(descriptor));
    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   path, 3) == TB_SYMBOL_SUCCESS);
    view = wait_source(fixture, 3);
    CHECK(view.raw.complete && view.line_limit && view.lines == 32768 && !view.columns);
    CHECK(tb_symbol_browser_source_text(fixture->browser,
                                        (TbSymbolBrowserPosition_t) {
                                            .pane = 3,
                                            .item = 32767,
                                        },
                                        &line));
    CHECK(!line.bytes && !line.data[0]);
    source_cleaned(fixture, 3);
    CHECK(!unlink(path));
}


static void source_recovery(Fixture_t *fixture)
{
    TbSourcePreviewView_t old;
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &old));
    size_t used             = fixture->frontend.used;
    size_t limit            = fixture->frontend.limit;
    fixture->frontend.limit = used;
    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   NULL, 3) == TB_SYMBOL_RESOURCE_FAILURE);
    fixture->frontend.limit = limit;
    CHECK(fixture->frontend.used == used);
    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   NULL, 3) == TB_SYMBOL_SUCCESS);
    tb_symbol_browser_source_cancel(fixture->browser, 3);
    source_cleaned(fixture, 3);
    CHECK(tb_symbol_browser_source_outcome(fixture->browser, 3) == TB_SYMBOL_CANCELLED);
    TbSourcePreviewView_t view;
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &view) && view.raw.identity == old.raw.identity);

    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   NULL, 3) == TB_SYMBOL_SUCCESS);
    for (unsigned i = 0; i < 64; ++i)
        (void)tb_symbol_browser_step(fixture->browser);
    tb_symbol_helper_close(fixture->helper);
    for (unsigned i = 0; i < 10000 && tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_STOPPING;
         ++i)
        pump(fixture);
    for (unsigned i = 0; i < 64; ++i)
        (void)tb_symbol_browser_step(fixture->browser);
    CHECK(tb_symbol_browser_source_outcome(fixture->browser, 3) != TB_SYMBOL_PENDING);
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &view) && view.raw.identity == old.raw.identity);
    CHECK(tb_symbol_browser_restart(fixture->browser));
    for (unsigned i = 0; i < 10000 && tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_READY; ++i)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
    CHECK(tb_symbol_browser_source_cleanup(fixture->browser, 3));
    source_cleaned(fixture, 3);
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &view) && view.raw.identity == old.raw.identity);
}


/* Synthetic expected-checksum evidence isolates the displayed-byte consumer:
 * native line-table MD5 decoding has its separate maintained fixture suite. */
static void source_checks(Fixture_t *fixture, TbSymbolDetailView_t detail, TbSymbolDetailSource_t source)
{
    TbSymbolBudget_t construction;
    TbSymbolBudget_t evidence_account;
    CHECK(tb_symbol_budget_init_child(&construction, 16 * 1024 * 1024, &fixture->frontend));
    CHECK(tb_symbol_budget_init_child(&evidence_account, 16 * 1024 * 1024, &fixture->frontend));
    TbSymbolEvidenceIds_t    evidence_ids = {0};
    TbSymbolFrontendLimits_t limits;
    tb_symbol_frontend_limits_defaults(&limits);
    TbSymbolEvidence_t *evidence = tb_symbol_evidence_create(fixture->artifacts, &evidence_ids,
                                                             (TbSymbolEvidenceBudgets_t) {
                                                                 .frontend     = &fixture->frontend,
                                                                 .evidence     = &evidence_account,
                                                                 .construction = &construction,
                                                             },
                                                             limits.evidence);
    CHECK(evidence);
    TbSymbolHelperConfig_t helper_config;
    tb_symbol_helper_defaults(&helper_config);
    fixture->direct_helper = tb_symbol_helper_create(&helper_config, &fixture->frontend);
    CHECK(fixture->direct_helper && tb_symbol_helper_start(fixture->direct_helper, NULL));
    for (unsigned i = 0;
         i < 10000 && tb_symbol_helper_state(fixture->direct_helper) != TB_SYMBOL_HELPER_READY; ++i)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->direct_helper) == TB_SYMBOL_HELPER_READY);
    TbSymbolResultIds_t     ids   = {0};
    TbSymbolEvidenceClaim_t claim = {
        .kind          = TB_SYMBOL_CLAIM_DWARF_SOURCE,
        .coverage      = TB_SYMBOL_CLAIM_COMPLETE,
        .record        = detail.record,
        .section       = detail.record.section_index,
        .section_bytes = detail.section_bytes,
        .selector      = 1,
    };
    TbSymbolEvidencePlan_t   plan;
    TbSymbolEvidenceBuild_t *build = NULL;
    CHECK(tb_symbol_evidence_begin(
              evidence,
              (TbSymbolEvidenceRequest_t) {
                  .context = detail.capture.context,
                  .request =
                      {
                          .request    = ++ids.request,
                          .consumer   = 200,
                          .revision   = detail.capture.revision,
                          .generation = 1,
                      },
                  .process_generation = tb_symbol_helper_process_generation(fixture->direct_helper),
                  .claims             = &claim,
                  .claim_count        = 1,
              },
              &plan, &build) == TB_SYMBOL_SUCCESS);
    TbSymbolOutcome_e outcome;
    do {
        outcome = tb_symbol_evidence_step(build, 256);
    } while (outcome == TB_SYMBOL_PENDING);
    CHECK(outcome == TB_SYMBOL_SUCCESS);
    TbSymbolEvidenceFact_t *fact = NULL;
    CHECK(tb_symbol_evidence_finish(build, plan, TB_SYMBOL_SUCCESS, &fact) == TB_SYMBOL_SUCCESS);
    struct stat root;
    CHECK(!stat(tb_symbol_browser_storage(fixture->browser), &root));
    fixture->direct = tb_source_preview_create((TbSourcePreviewConfig_t) {
        .helper       = fixture->direct_helper,
        .artifacts    = fixture->artifacts,
        .frontend     = &fixture->frontend,
        .construction = &construction,
        .identities   = &ids,
        .consumer     = 200,
        .root         = tb_symbol_browser_storage(fixture->browser),
        .root_key =
            {
                .device = (uint64_t)root.st_dev,
                .inode  = (uint64_t)root.st_ino,
            },
        .file_bytes = 256 * 1024 * 1024,
    });
    CHECK(fixture->direct);
    char path[]     = "/tmp/tb-symbol-md5-XXXXXX";
    int  descriptor = mkstemp(path);
    CHECK(descriptor >= 0 && write(descriptor, "abc", 3) == 3 && !close(descriptor));
    static const unsigned char expected[] = {0x90, 0x01, 0x50, 0x98, 0x3c, 0xd2, 0x4f, 0xb0,
                                             0xd6, 0x96, 0x3f, 0x7d, 0x28, 0xe1, 0x7f, 0x72};
    source.md5_available                  = true;
    memcpy(source.md5, expected, sizeof(expected));
    for (unsigned pass = 0; pass < 2; ++pass) {
        TbSourcePreviewRequest_t request = {
            .artifact   = detail.capture,
            .record     = detail.record,
            .source     = source,
            .support    = fact,
            .local_path = path,
        };
        CHECK(tb_source_preview_request(fixture->direct, request) == TB_SYMBOL_SUCCESS);
        for (unsigned i = 0; i < 20000 && tb_source_preview_busy(fixture->direct); ++i)
            pump(fixture);
        CHECK(!tb_source_preview_busy(fixture->direct));
        TbSourcePreviewView_t view;
        CHECK(tb_source_preview_view(fixture->direct, &view) && view.raw.complete && view.raw.bytes == 3);
        CHECK(view.correspondence == (pass ? TB_SYMBOL_SOURCE_CHECK_MISMATCH : TB_SYMBOL_SOURCE_CHECK_MATCH));
        source.md5[0] ^= 1U;
    }
    CHECK(tb_symbol_evidence_withdraw(fact));
    TbSourcePreviewView_t view;
    CHECK(!tb_source_preview_view(fixture->direct, &view));
    tb_source_preview_shutdown(fixture->direct);
    CHECK(tb_source_preview_destroy(fixture->direct));
    fixture->direct = NULL;
    tb_symbol_helper_close(fixture->direct_helper);
    bool helper_destroyed = false;
    for (unsigned i = 0; i < 10000; ++i) {
        if (tb_symbol_helper_destroy(fixture->direct_helper)) {
            fixture->direct_helper = NULL;
            helper_destroyed       = true;
            break;
        }
        pump(fixture);
    }
    CHECK(helper_destroyed);
    tb_symbol_evidence_release(fact);
    for (unsigned i = 0; i < 1000 && !tb_symbol_evidence_destroy(evidence); ++i)
        (void)tb_symbol_evidence_collect(evidence);
    CHECK(!evidence_account.used && !construction.used && !unlink(path));
}


static void inspect(Fixture_t *fixture, const char *path)
{
    uint64_t first  = open_artifact(fixture, path);
    uint64_t second = open_artifact(fixture, path);
    CHECK(first != second);
    TbSymbolBrowserSearch_t request = search_request(first, "duplicate_counter");
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    request.selected = second;
    CHECK(tb_symbol_browser_search(fixture->browser, 1, request) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t left  = wait_query(fixture, 0);
    TbSymbolMergedView_t right = wait_query(fixture, 1);
    CHECK(left.total == 2 && right.total == 2 && left.query.request != right.query.request);

    TbSymbolWindowRow_t  a;
    TbSymbolWindowRow_t  b;
    TbSymbolWindowView_t scope;
    size_t               member;
    CHECK(tb_symbol_browser_row(fixture->browser,
                                (TbSymbolBrowserPosition_t) {
                                    .pane = 0,
                                    .item = 0,
                                },
                                &member, &scope, &a));
    CHECK(scope.cursor.capture.context == first);
    CHECK(tb_symbol_browser_row(fixture->browser,
                                (TbSymbolBrowserPosition_t) {
                                    .pane = 0,
                                    .item = 1,
                                },
                                &member, &scope, &b));
    CHECK(!tb_symbol_record_equal(&a.identity, &b.identity));
    CHECK(a.fields[TB_SYMBOL_INDEX_SOURCE_PATH].available);
    CHECK(tb_symbol_browser_detail_outcome(fixture->browser, 0) == TB_SYMBOL_UNSUPPORTED);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {
                                                          .pane = 0,
                                                          .item = 0,
                                                      }) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {
                                                          .pane = 1,
                                                          .item = 0,
                                                      }) == TB_SYMBOL_SUCCESS);
    TbSymbolDetailView_t left_detail  = wait_details(fixture, 0);
    TbSymbolDetailView_t right_detail = wait_details(fixture, 1);
    CHECK(left_detail.capture.context == first && right_detail.capture.context == second);
    CHECK(left_detail.sources && right_detail.sources);
    TbSymbolDetailSource_t source;
    CHECK(tb_symbol_browser_detail_source(fixture->browser,
                                          (TbSymbolBrowserPosition_t) {
                                              .pane = 0,
                                              .item = 0,
                                          },
                                          &source));
    CHECK(source.has_line && source.path.bytes);
    source_checks(fixture, left_detail, source);
    TbSymbolPreparedFact_t *recorded = NULL;
    CHECK(tb_symbol_browser_prepare_source(fixture->browser, (TbSymbolBrowserPosition_t) {
        .pane = 0,
        .item = 0
    }, &recorded) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedView_t prepared_view;
    CHECK(tb_symbol_prepared_view(recorded, &prepared_view));
    CHECK(prepared_view.action == TB_SYMBOL_PREPARE_SOURCE && prepared_view.location.line == source.line);
    CHECK(tb_symbol_record_equal(&prepared_view.location.source_record, &source.owner) &&
          prepared_view.location.source_derivation == source.derivation);
    CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {
        .pane = 0,
        .item = 0
    }, TB_SYMBOL_PREPARE_MEMORY) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {
        .pane = 0,
        .item = 0
    }) == TB_SYMBOL_RESOURCE_FAILURE);
    TbSymbolPreparedFact_t *data_location = wait_prepared(fixture, 0);
    CHECK(tb_symbol_prepared_view(data_location, &prepared_view));
    CHECK(prepared_view.action == TB_SYMBOL_PREPARE_MEMORY &&
          prepared_view.location.kind == TB_SYMBOL_PREPARE_DATA && prepared_view.location.address &&
          tb_symbol_record_equal(&prepared_view.location.record, &left_detail.record));


    CHECK(tb_symbol_browser_source(fixture->browser,
                                   (TbSymbolBrowserPosition_t) {
                                       .pane = 0,
                                       .item = 0,
                                   },
                                   NULL, 3) == TB_SYMBOL_SUCCESS);
    TbSourcePreviewView_t preview = wait_source(fixture, 3);
    CHECK(preview.artifact.context == first && preview.raw.complete && preview.lines);
    CHECK(preview.selected_line == source.line && !preview.line_limit);
    CHECK(preview.correspondence == TB_SYMBOL_SOURCE_CHECK_RECORDED ||
          preview.correspondence == TB_SYMBOL_SOURCE_CHECK_MATCH);
    TbSymbolMatchText_t line;
    CHECK(tb_symbol_browser_source_line(fixture->browser,
                                        (TbSymbolBrowserPosition_t) {
                                            .pane = 3,
                                            .item = source.line - 1,
                                        },
                                        &line));
    CHECK(line.bytes >= strlen("duplicate_counter"));
    bool found = false;
    for (size_t i = 0; i <= line.bytes - strlen("duplicate_counter"); ++i) {
        if (!memcmp(line.data + i, "duplicate_counter", strlen("duplicate_counter")))
            found = true;
    }
    CHECK(found);
    /* A failed explicit mapping cannot replace the previous accepted bytes. */
    source_edges(fixture);
    source_recovery(fixture);
    source_cleaned(fixture, 3);
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &preview));
    TbSymbolOutcome_e next_source = tb_symbol_browser_source(fixture->browser,
                                                             (TbSymbolBrowserPosition_t) {
                                                                 .pane = 0,
                                                                 .item = 0,
                                                             },
                                                             "/no-such-symbol-source/absent.c", 3);
    if (next_source != TB_SYMBOL_SUCCESS)
        fprintf(stderr, "Source replacement %u; cleanup %u: %s\n", next_source,
                tb_symbol_browser_source_outcome(fixture->browser, 3),
                tb_symbol_browser_source_error(fixture->browser, 3));
    CHECK(next_source == TB_SYMBOL_SUCCESS);
    for (unsigned i = 0;
         i < 10000 && tb_symbol_browser_source_outcome(fixture->browser, 3) == TB_SYMBOL_PENDING; ++i)
        pump(fixture);
    CHECK(tb_symbol_browser_source_outcome(fixture->browser, 3) == TB_SYMBOL_OPERATIONAL_FAILURE);
    TbSourcePreviewView_t preserved;
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &preserved));
    CHECK(preserved.raw.identity == preview.raw.identity && preserved.raw.data == preview.raw.data);

    request = search_request(0, "duplicate_counter");
    CHECK(tb_symbol_browser_search(fixture->browser, 2, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 2).total == 4);
    /* Supersede a not-yet-prepared query. Its borrowed patterns and recipes must
     * survive bounded retirement while the new fixed scope is constructed. */
    request = search_request(second, "overload");
    CHECK(tb_symbol_browser_search(fixture->browser, 1, request) == TB_SYMBOL_SUCCESS);
    request = search_request(second, "Device::method");
    CHECK(tb_symbol_browser_search(fixture->browser, 1, request) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t replaced = wait_query(fixture, 1);
    /* GCC retains separate abstract and concrete subprogram definitions. */
    CHECK(replaced.total == 2);
    CHECK(tb_symbol_browser_row(fixture->browser,
                                (TbSymbolBrowserPosition_t) {
                                    .pane = 1,
                                    .item = 0,
                                },
                                &member, &scope, &a));
    CHECK(tb_symbol_browser_row(fixture->browser,
                                (TbSymbolBrowserPosition_t) {
                                    .pane = 1,
                                    .item = 1,
                                },
                                &member, &scope, &b));
    CHECK(!tb_symbol_record_equal(&a.identity, &b.identity));
    CHECK(a.fields[TB_SYMBOL_INDEX_NAME].text.bytes == strlen("method"));
    CHECK(!memcmp(a.fields[TB_SYMBOL_INDEX_NAME].text.data, "method", strlen("method")));
    CHECK(!memcmp(b.fields[TB_SYMBOL_INDEX_NAME].text.data, "method", strlen("method")));
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {
                                                          .pane = 1,
                                                          .item = 0,
                                                      }) == TB_SYMBOL_SUCCESS);
    right_detail = wait_details(fixture, 1);
    CHECK(right_detail.flags & TB_SYMBOL_DETAIL_SIGNATURE_PRESENT);
    CHECK(right_detail.fields[TB_SYMBOL_DETAIL_SIGNATURE].bytes && right_detail.relationships);
    CHECK((right_detail.flags & TB_SYMBOL_DETAIL_INLINE_EXAMINED) && right_detail.inline_instances);
    TbSymbolDetailInline_t instance;
    CHECK(tb_symbol_browser_detail_inline(fixture->browser,
                                          (TbSymbolBrowserPosition_t) {
                                              .pane = 1,
                                              .item = 0,
                                          },
                                          &instance));
    CHECK(instance.origin_available && instance.record.content_id == right_detail.record.content_id);
    CHECK(instance.status[1] == TB_SYMBOL_CONSTANT_FOUND && instance.coordinates[1]);

    CHECK(tb_symbol_browser_close(fixture->browser, first));
    CHECK(!tb_symbol_prepared_view(recorded, &prepared_view));
    CHECK(!tb_symbol_prepared_view(data_location, &prepared_view));
    tb_symbol_prepared_release(recorded);
    tb_symbol_prepared_release(data_location);

    bool historical;
    CHECK(tb_symbol_browser_view(fixture->browser, 0, &left, &historical) && historical);
    CHECK(tb_symbol_browser_view(fixture->browser, 2, &left, &historical) && historical);
    CHECK(tb_symbol_browser_view(fixture->browser, 1, &right, &historical) && !historical);
    CHECK(tb_symbol_browser_detail_view(fixture->browser, 0, &left_detail, &historical) && historical);
    CHECK(tb_symbol_browser_detail_view(fixture->browser, 1, &right_detail, &historical) && !historical);
    CHECK(tb_symbol_browser_source_view(fixture->browser, 3, &preview) && preview.historical);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {
                                                          .pane = 0,
                                                          .item = 0,
                                                      }) == TB_SYMBOL_STALE);
    CHECK(tb_symbol_browser_navigate(fixture->browser, 0, 0, false) == TB_SYMBOL_STALE);
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_count(fixture->browser) != 1; ++i)
        pump(fixture);
    CHECK(tb_symbol_browser_count(fixture->browser) == 1);

    request                    = search_request(second, "duplicate_counter");
    request.filters.provenance = TB_SYMBOL_SEARCH_SYMTAB | TB_SYMBOL_SEARCH_DYNSYM;
    CHECK(tb_symbol_browser_search(fixture->browser, 1, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 1).total == 2);
    CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {
        .pane = 1,
        .item = 0
    }, TB_SYMBOL_PREPARE_WATCH) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedFact_t *elf_location = wait_prepared(fixture, 1);
    CHECK(tb_symbol_prepared_view(elf_location, &prepared_view));
    CHECK(prepared_view.location.record.kind == TB_SYMBOL_RECORD_SYMTAB && prepared_view.location.bytes == 4);
    tb_symbol_prepared_release(elf_location);
    CHECK(tb_symbol_browser_close(fixture->browser, second));
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_count(fixture->browser); ++i)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));
}


static void rejected_open(Fixture_t *fixture, const char *path)
{
    CHECK(tb_symbol_browser_open(fixture->browser, path) == TB_SYMBOL_ADMITTED);
    tb_symbol_browser_cancel_open(fixture->browser);
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_pending(fixture->browser); ++i)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));

    CHECK(tb_symbol_browser_open(fixture->browser, path) == TB_SYMBOL_ADMITTED);
    for (unsigned i = 0; i < 10000 && tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_READY;
         ++i) {
        tb_symbol_helper_pump_with_release(fixture->helper, receive, released, fixture);
        (void)poll(NULL, 0, 1);
    }
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
    CHECK(tb_symbol_browser_step(fixture->browser) == TB_SYMBOL_PENDING);
    tb_symbol_browser_cancel_open(fixture->browser);
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_pending(fixture->browser); ++i)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));

    char malformed[] = "/tmp/tb-symbol-malformed-XXXXXX";
    int  descriptor  = mkstemp(malformed);
    CHECK(descriptor >= 0 && write(descriptor, "not an ELF", 10) == 10 && !close(descriptor));
    CHECK(tb_symbol_browser_open(fixture->browser, malformed) == TB_SYMBOL_ADMITTED);
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_pending(fixture->browser); ++i)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser) && !tb_symbol_browser_pending(fixture->browser));
    CHECK(strstr(tb_symbol_browser_status(fixture->browser), "malformed input"));
    CHECK(!unlink(malformed));
}


static void reconstruct(Fixture_t *fixture, const char *path)
{
    uint64_t                context = open_artifact(fixture, path);
    TbSymbolBrowserSearch_t request = search_request(context, "");
    request.filters.provenance      = TB_SYMBOL_SEARCH_SYMTAB | TB_SYMBOL_SEARCH_DYNSYM;
    CHECK(tb_symbol_browser_search(fixture->browser, 4, request) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t first = wait_query(fixture, 4);
    CHECK(first.total > TB_SYMBOL_WINDOW_ROWS && first.end == TB_SYMBOL_WINDOW_ROWS);
    CHECK(tb_symbol_browser_navigate(fixture->browser, 4, first.end, false) == TB_SYMBOL_SUCCESS);
    TbSymbolMergedView_t second = wait_query(fixture, 4);
    CHECK(second.begin == first.end && second.total == first.total);
    /* Exhaustion cannot replace the published window or consume a draft. */
    size_t limit            = fixture->frontend.limit;
    fixture->frontend.limit = fixture->frontend.used;
    CHECK(tb_symbol_browser_search(fixture->browser, 4, request) == TB_SYMBOL_RESOURCE_FAILURE);
    fixture->frontend.limit = limit;
    TbSymbolMergedView_t preserved;
    bool                 historical;
    CHECK(tb_symbol_browser_view(fixture->browser, 4, &preserved, &historical) && !historical);
    CHECK(preserved.begin == second.begin && preserved.query.request == second.query.request);

    tb_symbol_helper_close(fixture->helper);
    for (unsigned i = 0; i < 10000 && tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_STOPPING;
         ++i)
        pump(fixture);
    CHECK(tb_symbol_browser_view(fixture->browser, 4, &preserved, &historical) && !historical);
    CHECK(tb_symbol_browser_restart(fixture->browser));
    for (unsigned i = 0; i < 10000 && tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_READY; ++i)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
    CHECK(tb_symbol_browser_navigate(fixture->browser, 4, second.begin, true) == TB_SYMBOL_SUCCESS);
    preserved = wait_query(fixture, 4);
    CHECK(preserved.begin == second.begin && preserved.end == second.end && preserved.total == second.total);
    CHECK(!memcmp(preserved.sequence, second.sequence, sizeof(second.sequence)));
    tb_symbol_browser_retire_pane(fixture->browser, 4);
    CHECK(!tb_symbol_browser_view(fixture->browser, 4, &preserved, &historical));
    for (unsigned i = 0; i < 1000; ++i)
        pump(fixture);
    CHECK(tb_symbol_browser_search(fixture->browser, 4, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 4).total == first.total);
    CHECK(tb_symbol_browser_close(fixture->browser, context));
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_count(fixture->browser); ++i)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));
}


static void companion(Fixture_t *fixture, const char *primary_path)
{
    uint64_t                primary = open_artifact(fixture, primary_path);
    TbSymbolBrowserSearch_t request = search_request(primary, "counter");
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    CHECK(!wait_query(fixture, 0).total);
    CHECK(tb_symbol_browser_discover(fixture->browser, primary, NULL) == TB_SYMBOL_SUCCESS);
    for (unsigned i = 0;
         i < 20000 && tb_symbol_browser_companion_outcome(fixture->browser) == TB_SYMBOL_PENDING; ++i)
        pump(fixture);
    if (tb_symbol_browser_companion_outcome(fixture->browser) != TB_SYMBOL_SUCCESS)
        fprintf(stderr, "Companion: %s\n", tb_symbol_browser_status(fixture->browser));
    CHECK(tb_symbol_browser_companion_outcome(fixture->browser) == TB_SYMBOL_SUCCESS);
    CHECK(tb_symbol_browser_count(fixture->browser) == 2);
    TbSymbolBrowserArtifact_t attached;
    CHECK(tb_symbol_browser_artifact(fixture->browser, 0, &attached));
    CHECK(attached.primary == primary && attached.context != primary);
    for (unsigned i = 0; i < 1000; ++i)
        pump(fixture);
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 0).total == 1);
    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {
                                                          .pane = 0,
                                                          .item = 0,
                                                      }) == TB_SYMBOL_SUCCESS);
    CHECK(wait_details(fixture, 0).capture.context == attached.context);
    CHECK(tb_symbol_browser_detach(fixture->browser, primary) == TB_SYMBOL_SUCCESS);
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_count(fixture->browser) != 1; ++i)
        pump(fixture);
    CHECK(tb_symbol_browser_count(fixture->browser) == 1);
    bool                 historical;
    TbSymbolMergedView_t view;
    CHECK(tb_symbol_browser_view(fixture->browser, 0, &view, &historical) && historical);
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    CHECK(!wait_query(fixture, 0).total);
    CHECK(tb_symbol_browser_close(fixture->browser, primary));
    for (unsigned i = 0; i < 10000 && tb_symbol_browser_count(fixture->browser); ++i)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));
}


static void prepare_locations(Fixture_t *fixture, const char *path, bool indexed)
{
    uint64_t context = open_artifact(fixture, path);
    TbSymbolBrowserSearch_t request = search_request(context, "duplicate_counter");
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 0).total == 2);
    CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {0},
                                    TB_SYMBOL_PREPARE_MEMORY) == TB_SYMBOL_SUCCESS);
    tb_symbol_browser_cancel(fixture->browser, 0);
    uint64_t cancelled_deadline = tb_gdb_now_ms() + 3000;
    while (tb_symbol_browser_prepare_outcome(fixture->browser, 0) == TB_SYMBOL_PENDING &&
           tb_gdb_now_ms() < cancelled_deadline)
        pump(fixture);
    CHECK(tb_symbol_browser_prepare_outcome(fixture->browser, 0) == TB_SYMBOL_CANCELLED);
    CHECK(!tb_symbol_browser_prepared(fixture->browser, 0));

    TbSymbolPreparedFact_t *facts[2];
    TbSymbolPreparedView_t views[2];
    for (size_t i = 0; i < 2; ++i) {
        TbSymbolBrowserPosition_t position = {
            .pane = 0,
            .item = i
        };
        CHECK(tb_symbol_browser_prepare(fixture->browser, position,
                                        i ? TB_SYMBOL_PREPARE_MEMORY : TB_SYMBOL_PREPARE_WATCH) ==
              TB_SYMBOL_SUCCESS);
        CHECK(tb_symbol_browser_details(fixture->browser, position) == TB_SYMBOL_RESOURCE_FAILURE);
        facts[i] = wait_prepared(fixture, 0);
        CHECK(tb_symbol_prepared_view(facts[i], &views[i]));
        CHECK(views[i].capture.context == context && views[i].location.kind == TB_SYMBOL_PREPARE_DATA);
        if (!i)
            CHECK(views[i].scalar && views[i].scalar->kind == TB_SYMBOL_SCALAR_SIGNED &&
                  views[i].scalar->bytes == 4 && views[i].location.bytes == 4);
        else
            CHECK(!views[i].scalar);
        if (indexed) {
            const TbSymbolEvidenceClaim_t *claims;
            size_t count;
            CHECK(tb_symbol_prepared_claims(facts[i], &claims, &count) && (i ? count == 2 : count > 2));
            CHECK(claims[1].kind == TB_SYMBOL_CLAIM_ADDRESS_TABLE && claims[1].length == 8 &&
                  claims[1].section != claims[0].section);
        }
    }
    CHECK(!tb_symbol_record_equal(&views[0].location.record, &views[1].location.record));
    CHECK(views[0].location.address != views[1].location.address);

    CHECK(tb_symbol_browser_details(fixture->browser, (TbSymbolBrowserPosition_t) {0}) == TB_SYMBOL_SUCCESS);
    TbSymbolDetailView_t detail = wait_details(fixture, 0);
    CHECK(detail.sources);
    TbSymbolPreparedFact_t *source = NULL;
    TbSymbolOutcome_e source_outcome = tb_symbol_browser_prepare_source(fixture->browser,
        (TbSymbolBrowserPosition_t) {0}, &source);
    TbSymbolPreparedView_t source_view;
    if (indexed) {
        /* The existing Source profile treats declaration file zero as absent;
         * Clang uses it here. Indexed storage preparation remains independent. */
        CHECK(source_outcome == TB_SYMBOL_UNSUPPORTED && !source);
    } else {
        CHECK(source_outcome == TB_SYMBOL_SUCCESS);
        CHECK(tb_symbol_prepared_view(source, &source_view) && source_view.location.path && source_view.location.line);
        CHECK(tb_symbol_browser_source_prepared(fixture->browser, source, NULL, 3) == TB_SYMBOL_SUCCESS);
        TbSourcePreviewView_t opened = wait_source(fixture, 3);
        CHECK(opened.raw.complete && opened.selected_line == source_view.location.line);
        CHECK(tb_symbol_record_equal(&opened.record, &source_view.location.record));
        CHECK(opened.correspondence == TB_SYMBOL_SOURCE_CHECK_RECORDED);
        source_cleaned(fixture, 3);
    }

    request = search_request(context, "symbol_result");
    request.filters.provenance = TB_SYMBOL_SEARCH_SYMTAB;
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 0).total == 1);
    CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {0},
                                    TB_SYMBOL_PREPARE_WATCH) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedFact_t *elf = wait_prepared(fixture, 0);
    TbSymbolPreparedView_t elf_view;
    CHECK(tb_symbol_prepared_view(elf, &elf_view) && elf_view.location.bytes == 4 &&
          elf_view.location.record.kind == TB_SYMBOL_RECORD_SYMTAB);

    request = search_request(context, "main");
    request.filters.name.mode = TB_SYMBOL_MATCH_EXACT;
    CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
    CHECK(wait_query(fixture, 0).total == 1);
    CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {0},
                                    TB_SYMBOL_PREPARE_DISASSEMBLY) == TB_SYMBOL_SUCCESS);
    TbSymbolPreparedFact_t *code = wait_prepared(fixture, 0);
    TbSymbolPreparedView_t code_view;
    CHECK(tb_symbol_prepared_view(code, &code_view) && code_view.location.kind == TB_SYMBOL_PREPARE_CODE);

    /* Helper cache/lifetime is independent of retained validated facts. */
    tb_symbol_helper_close(fixture->helper);
    uint64_t deadline = tb_gdb_now_ms() + 3000;
    while (tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_IDLE && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_IDLE);
    CHECK(tb_symbol_prepared_view(facts[0], &views[0]));
    if (source)
        CHECK(tb_symbol_prepared_view(source, &source_view));
    CHECK(tb_symbol_browser_restart(fixture->browser));
    deadline = tb_gdb_now_ms() + 3000;
    while (tb_symbol_helper_state(fixture->helper) != TB_SYMBOL_HELPER_READY && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(tb_symbol_helper_state(fixture->helper) == TB_SYMBOL_HELPER_READY);
    CHECK(tb_symbol_prepared_view(elf, &elf_view) && tb_symbol_prepared_view(code, &code_view));

    CHECK(tb_symbol_browser_close(fixture->browser, context));
    CHECK(!tb_symbol_prepared_view(facts[0], &views[0]) && !tb_symbol_prepared_view(source, &source_view));
    CHECK(!tb_symbol_prepared_view(elf, &elf_view) && !tb_symbol_prepared_view(code, &code_view));
    tb_symbol_prepared_release(facts[0]);
    tb_symbol_prepared_release(facts[1]);
    tb_symbol_prepared_release(source);
    tb_symbol_prepared_release(elf);
    tb_symbol_prepared_release(code);
    deadline = tb_gdb_now_ms() + 3000;
    while (tb_symbol_browser_count(fixture->browser) && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));
    puts("PASS exact DWARF/ELF preparation, independent facts, shared slot and restart/closure lifetimes");
}


static void scalar_profiles(Fixture_t *fixture, const char *path)
{
    static const struct {
        const char *name;
        TbSymbolScalarKind_e kind;
        unsigned bytes;
        bool read_only;
    } profiles[] = {
        {"native_scalar_enum", TB_SYMBOL_SCALAR_ENUM, 4, false},
        {"native_scalar_boolean", TB_SYMBOL_SCALAR_BOOLEAN, 1, false},
        {"native_scalar_single", TB_SYMBOL_SCALAR_BINARY32, 4, false},
        {"native_scalar_double", TB_SYMBOL_SCALAR_BINARY64, 8, false},
        {"native_scalar_pointer", TB_SYMBOL_SCALAR_POINTER, 8, false},
        {"native_scalar_constant", TB_SYMBOL_SCALAR_SIGNED, 8, true}
    };
    uint64_t context = open_artifact(fixture, path);
    for (size_t i = 0; i < sizeof(profiles) / sizeof(profiles[0]); ++i) {
        TbSymbolBrowserSearch_t request = search_request(context, profiles[i].name);
        request.filters.name.mode = TB_SYMBOL_MATCH_EXACT;
        CHECK(tb_symbol_browser_search(fixture->browser, 0, request) == TB_SYMBOL_SUCCESS);
        CHECK(wait_query(fixture, 0).total == 1);
        CHECK(tb_symbol_browser_prepare(fixture->browser, (TbSymbolBrowserPosition_t) {0},
                                         TB_SYMBOL_PREPARE_WATCH) == TB_SYMBOL_SUCCESS);
        TbSymbolPreparedFact_t *fact = wait_prepared(fixture, 0);
        TbSymbolPreparedView_t selected;
        CHECK(tb_symbol_prepared_view(fact, &selected) && selected.scalar);
        CHECK(selected.scalar->kind == profiles[i].kind && selected.scalar->bytes == profiles[i].bytes &&
              selected.scalar->read_only == profiles[i].read_only);
        if (profiles[i].kind == TB_SYMBOL_SCALAR_ENUM) {
            CHECK(selected.scalar->enum_signed && selected.scalar->enumerators == 2);
            CHECK(!strcmp(selected.scalar->values[0].name, "cold") &&
                  selected.scalar->values[0].bits == UINT32_MAX);
            CHECK(!strcmp(selected.scalar->values[1].name, "warm") && selected.scalar->values[1].bits == 7);
        }
        tb_symbol_prepared_release(fact);
    }
    CHECK(tb_symbol_browser_close(fixture->browser, context));
    uint64_t deadline = tb_gdb_now_ms() + 3000;
    while (tb_symbol_browser_count(fixture->browser) && tb_gdb_now_ms() < deadline)
        pump(fixture);
    CHECK(!tb_symbol_browser_count(fixture->browser));
    puts("PASS native scalar metadata, enum names, qualifiers, pointer storage and IEEE candidates");
}


int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--symbol-worker"))
        return tb_symbol_worker_main(3);
    CHECK(argc == 3 || (argc == 4 && !strcmp(argv[3], "--indexed-locations")));
    char *path = realpath(argv[1], NULL);
    CHECK(path);
    Fixture_t              fixture = {0};
    TbSymbolHelperConfig_t config;
    tb_symbol_helper_defaults(&config);
    CHECK(tb_symbol_budget_init(&fixture.frontend, config.frontend_bytes));
    fixture.helper = tb_symbol_helper_create(&config, &fixture.frontend);
    fixture.artifacts =
        tb_symbol_artifacts_create(256 * 1024 * 1024, 1024 * 1024 * 1024, &fixture.ids, &fixture.frontend);
    CHECK(fixture.helper && fixture.artifacts);
    fixture.browser =
        tb_symbol_browser_create(fixture.helper, fixture.artifacts, &fixture.frontend, 256 * 1024 * 1024);
    CHECK(fixture.browser && tb_symbol_helper_state(fixture.helper) == TB_SYMBOL_HELPER_IDLE);
    CHECK(!tb_symbol_browser_count(fixture.browser));
    CHECK(tb_symbol_browser_open(fixture.browser, "relative") == TB_SYMBOL_INVALID);
    CHECK(tb_symbol_helper_state(fixture.helper) == TB_SYMBOL_HELPER_IDLE);
    if (!getenv("TB_SYMBOL_PREPARATION_ONLY")) {
        rejected_open(&fixture, path);
        inspect(&fixture, path);
        char *primary_path = realpath(argv[2], NULL);
        CHECK(primary_path);
        companion(&fixture, primary_path);
        free(primary_path);
        char *self = realpath(argv[0], NULL);
        CHECK(self);
        reconstruct(&fixture, self);
        free(self);
    }
    prepare_locations(&fixture, path, argc == 4);
    scalar_profiles(&fixture, path);

    tb_symbol_browser_shutdown(fixture.browser);
    bool destroyed = false;
    for (unsigned i = 0; i < 20000 && !destroyed; ++i) {
        pump(&fixture);
        destroyed = tb_symbol_browser_destroy(fixture.browser);
    }
    CHECK(destroyed);
    fixture.browser = NULL;
    CHECK(tb_symbol_artifacts_destroy(fixture.artifacts));
    tb_symbol_helper_close(fixture.helper);
    for (unsigned i = 0; i < 10000; ++i) {
        if (tb_symbol_helper_destroy(fixture.helper)) {
            fixture.helper = NULL;
            break;
        }
        tb_symbol_helper_pump(fixture.helper, NULL, NULL);
        (void)poll(NULL, 0, 1);
    }
    CHECK(!fixture.helper && !fixture.frontend.used);
    free(path);
    puts("PASS offline artifact ownership, captured searches, independent panes and confirmed cleanup");

    return 0;
}
