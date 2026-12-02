#include "gdb/mi.h"
#include "../support/check.h"

#include <string.h>

typedef struct {
    uint64_t now;
    size_t   claims;
    size_t   releases;
    size_t   rejected;
    size_t   records;
    size_t   errors;
    TbMiStatus_e error;
} Events_t;

static bool claim(void *context, uint64_t token)
{
    Events_t *events = context;
    ++events->claims;
    return token == 7;
}


static void release(void *context, uint64_t token, bool rejected)
{
    Events_t *events = context;
    CHECK(token == 7);
    ++events->releases;
    events->rejected += rejected;
}


static uint64_t now(void *context)
{
    return ((Events_t *)context)->now;
}


static void emit(void *context, TbMiRecord_t *record, const TbMiError_t *error)
{
    Events_t *events = context;
    if (error) {
        CHECK(!record);
        ++events->errors;
        events->error = error->code;
    } else {
        CHECK(record);
        ++events->records;
        tb_mi_record_free(record);
    }
}


static void configure(TbMiParser_t *parser, Events_t *events)
{
    CHECK(tb_mi_parser_recovery(parser, (TbMiRecovery_t) {
        .claim   = claim,
        .release = release,
        .clock   = now,
        .context = events
    }));
}


static TbMiStatus_e feed(TbMiParser_t *parser, Events_t *events, const char *text,
                          size_t bytes, size_t chunk)
{
    TbMiStatus_e status = TB_MI_OK;
    for (size_t at = 0; at < bytes && status == TB_MI_OK;) {
        size_t count = bytes - at < chunk ? bytes - at : chunk;
        status = tb_mi_feed(parser, text + at, count, emit, events);
        at += count;
    }
    return status;
}


static char *blob(size_t bytes)
{
    CHECK(bytes >= 12);
    char *text = malloc(bytes + 2);
    CHECK(text);
    memcpy(text, "7^done,v=\"", 10);
    memset(text + 10, 'x', bytes - 11);
    text[bytes - 1] = '"';
    text[bytes]     = '\n';
    text[bytes + 1] = 0;
    return text;
}


static void check_blob(size_t bytes, size_t chunk, bool reject, bool fatal)
{
    Events_t events = {0};
    TbMiParser_t parser = {0};
    configure(&parser, &events);
    char *text = blob(bytes);
    TbMiStatus_e status = feed(&parser, &events, text, bytes + 1, chunk);
    CHECK((status != TB_MI_OK) == fatal);
    CHECK(events.errors == (size_t)fatal);
    CHECK(events.records == (size_t)(!reject && !fatal));
    CHECK(events.rejected == (size_t)reject);
    CHECK(events.releases == (size_t)!fatal);
    CHECK(parser.capacity <= TB_MI_REJECTION_BYTES);
    if (!fatal) {
        CHECK(tb_mi_feed(&parser, "8^done\r\n", 8, emit, &events) == TB_MI_OK);
        CHECK(events.records == (reject ? 1U : 2U));
    }
    free(text);
    tb_mi_parser_destroy(&parser);
}


static void values(size_t count, bool reject, bool fatal)
{
    CHECK(count > 1);
    size_t bytes = 10 + (count - 1) * 3;
    char *text = malloc(bytes + 1);
    CHECK(text);
    size_t at = 0;
    memcpy(text, "7^done,v=[", 10);
    at += 10;
    for (size_t i = 1; i < count; ++i) {
        if (i > 1)
            text[at++] = ',';
        text[at++] = '"';
        text[at++] = '"';
    }
    text[at++] = ']';
    text[at++] = '\n';
    CHECK(at <= bytes + 1);

    Events_t events = {0};
    TbMiParser_t parser = {0};
    configure(&parser, &events);
    CHECK((feed(&parser, &events, text, at, 4093) != TB_MI_OK) == fatal);
    CHECK(events.errors == (size_t)fatal && events.rejected == (size_t)reject);
    CHECK(events.records == (size_t)(!fatal && !reject));
    tb_mi_parser_destroy(&parser);
    free(text);
}


static void malformed(void)
{
    const char *tails[] = {"\\q\"", "\\x100\"", "\\777\"", "\",bad=[\"x\",a=\"y\"]",
                           "\",bad={\"x\"}", "\",script={\"x\",[]}", "\"junk"};
    for (size_t i = 0; i < sizeof(tails) / sizeof(tails[0]); ++i) {
        Events_t events = {0};
        TbMiParser_t parser = {0};
        configure(&parser, &events);
        char *text = blob(TB_MI_MAX_RECORD_BYTES + 32);
        CHECK(feed(&parser, &events, text, TB_MI_MAX_RECORD_BYTES, 4093) == TB_MI_OK);
        CHECK(tb_mi_feed(&parser, tails[i], strlen(tails[i]), emit, &events) == TB_MI_OK);
        CHECK(tb_mi_feed(&parser, "\n", 1, emit, &events) != TB_MI_OK);
        CHECK(events.errors == 1 && !events.rejected && !events.releases && !events.records);
        tb_mi_parser_destroy(&parser);
        free(text);
    }

    for (unsigned depth = 64; depth <= 65; ++depth) {
        char text[256];
        size_t at = 0;
        memcpy(text, "7^done,v=", 9);
        at = 9;
        for (unsigned i = 0; i < depth; ++i)
            text[at++] = '[';
        text[at++] = '"';
        text[at++] = '"';
        for (unsigned i = 0; i < depth; ++i)
            text[at++] = ']';
        text[at++] = '\n';
        Events_t events = {0};
        TbMiParser_t parser = {0};
        configure(&parser, &events);
        CHECK((feed(&parser, &events, text, at, 1) != TB_MI_OK) == (depth == 65));
        CHECK(events.records == (size_t)(depth == 64) && !events.rejected);
        tb_mi_parser_destroy(&parser);
    }
}


static void framing(void)
{
    const char *text = "7^done,a={script={\"a\\x00\\377\\7\\e\",\"b\"},b=[x={},x=[]]} \t\r\n8^done\n";
    for (size_t split = 0; split <= strlen(text); ++split) {
        Events_t events = {0};
        TbMiParser_t parser = {0};
        configure(&parser, &events);
        CHECK(tb_mi_feed(&parser, text, split, emit, &events) == TB_MI_OK);
        CHECK(tb_mi_feed(&parser, text + split, strlen(text) - split, emit, &events) == TB_MI_OK);
        CHECK(events.records == 2 && events.releases == 1 && !events.errors);
        tb_mi_parser_destroy(&parser);
    }
    for (size_t cut = 1; cut < 14; ++cut) {
        Events_t events = {0};
        TbMiParser_t parser = {0};
        configure(&parser, &events);
        CHECK(feed(&parser, &events, "7^done,v=\"tail", cut, 1) == TB_MI_OK);
        (void)tb_mi_finish(&parser, emit, &events);
        CHECK(events.errors == 1 && !events.records && !events.rejected);
        tb_mi_parser_destroy(&parser);
    }
}


static void deadlines(void)
{
    Events_t events = {0};
    TbMiParser_t parser = {0};
    configure(&parser, &events);
    CHECK(tb_mi_feed(&parser, "7", 1, emit, &events) == TB_MI_OK);
    events.now = 4999;
    CHECK(tb_mi_feed(&parser, "^done,v=\"", 9, emit, &events) == TB_MI_OK);
    CHECK(tb_mi_parser_deadline(&parser) == 5000);
    CHECK(tb_mi_parser_expire(&parser, emit, &events) == TB_MI_OK);
    events.now = 5000;
    CHECK(tb_mi_parser_expire(&parser, emit, &events) == TB_MI_LIMIT);
    CHECK(events.errors == 1 && !events.releases && !events.rejected);
    CHECK(tb_mi_feed(&parser, "x\"\n8^done\n", 11, emit, &events) == TB_MI_LIMIT);
    CHECK(events.errors == 1 && !events.records);
    tb_mi_parser_destroy(&parser);
}


int main(void)
{
    framing();
    deadlines();
    malformed();
    check_blob(TB_MI_MAX_RECORD_BYTES, 4093, false, false);
    check_blob(TB_MI_MAX_RECORD_BYTES + 1, 1, true, false);
    check_blob(TB_MI_REJECTION_BYTES, 65521, true, false);
    check_blob(TB_MI_REJECTION_BYTES + 1, 4093, false, true);
    values(TB_MI_MAX_VALUES, false, false);
    values(TB_MI_MAX_VALUES + 1, true, false);
    values(TB_MI_REJECTION_VALUES, true, false);
    values(TB_MI_REJECTION_VALUES + 1, false, true);
    puts("PASS bounded correlated rejection: chunking, grammar, byte/value/depth boundaries, "
         "EOF and deadlines");
    return 0;
}
