#include "symbol/match.h"

#include <stdlib.h>

struct tb_symbol_pattern {
    TbSymbolBudget_t        *account;
    TbSymbolPatternRequest_t request;
    unsigned char           *text;
    size_t                  *prefix;
    size_t                   copied;
    size_t                   compiling;
    size_t                   fallback;
    size_t                   bytes;
    uint64_t                 progress;
    TbSymbolOutcome_e        outcome;
};

static unsigned char fold(unsigned char byte, bool insensitive)
{
    return insensitive && byte >= 'A' && byte <= 'Z' ? (unsigned char)(byte + ('a' - 'A')) : byte;
}


TbSymbolPattern_t *tb_symbol_pattern_create(TbSymbolPatternRequest_t request, TbSymbolBudget_t *account)
{
    if (!account || (request.text.bytes && !request.text.data) ||
        request.mode < TB_SYMBOL_MATCH_EXACT || request.mode > TB_SYMBOL_MATCH_SUBSTRING) {
        return NULL;
    }

    size_t bytes = sizeof(TbSymbolPattern_t);
    size_t table = request.mode == TB_SYMBOL_MATCH_SUBSTRING ? request.text.bytes : 0;
    if (request.text.bytes > SIZE_MAX - bytes ||
        table > (SIZE_MAX - bytes - request.text.bytes) / sizeof(size_t)) {
        return NULL;
    }

    bytes += request.text.bytes + table * sizeof(size_t);
    if (!tb_symbol_budget_reserve(account, bytes))
        return NULL;

    TbSymbolPattern_t *pattern = calloc(1, sizeof(*pattern));
    if (!pattern)
        goto failed;

    if (request.text.bytes) {
        pattern->text = malloc(request.text.bytes);
        if (!pattern->text)
            goto failed;
    }
    if (table) {
        pattern->prefix = malloc(table * sizeof(*pattern->prefix));
        if (!pattern->prefix)
            goto failed;
        pattern->prefix[0] = 0;
    }

    pattern->account   = account;
    pattern->request   = request;
    pattern->bytes     = bytes;
    pattern->compiling = 1;

    return pattern;

failed:
    if (pattern) {
        free(pattern->prefix);
        free(pattern->text);
        free(pattern);
    }
    (void)tb_symbol_budget_release(account, bytes);

    return NULL;
}


TbSymbolOutcome_e tb_symbol_pattern_step(TbSymbolPattern_t *pattern, unsigned max_steps)
{
    if (!pattern || !max_steps || max_steps > 256)
        return TB_SYMBOL_MALFORMED;

    for (unsigned i = 0; i < max_steps && pattern->outcome == TB_SYMBOL_PENDING; ++i) {
        if (pattern->progress == UINT64_MAX) {
            pattern->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            break;
        }
        ++pattern->progress;
        if (pattern->copied < pattern->request.text.bytes) {
            pattern->text[pattern->copied] = fold(pattern->request.text.data[pattern->copied],
                pattern->request.ascii_insensitive);
            ++pattern->copied;
        } else if (pattern->prefix && pattern->compiling < pattern->copied) {
            unsigned char byte = pattern->text[pattern->compiling];
            if (byte == pattern->text[pattern->fallback]) {
                pattern->prefix[pattern->compiling++] = ++pattern->fallback;
            } else if (pattern->fallback) {
                pattern->fallback = pattern->prefix[pattern->fallback - 1];
            } else {
                pattern->prefix[pattern->compiling++] = 0;
            }
        } else {
            pattern->request.text.data = NULL;
            pattern->outcome = TB_SYMBOL_SUCCESS;
        }
    }

    return pattern->outcome;
}


bool tb_symbol_pattern_ready(const TbSymbolPattern_t *pattern)
{
    return pattern && pattern->outcome == TB_SYMBOL_SUCCESS;
}


bool tb_symbol_pattern_empty(const TbSymbolPattern_t *pattern)
{
    return tb_symbol_pattern_ready(pattern) && !pattern->request.text.bytes;
}


uint64_t tb_symbol_pattern_progress(const TbSymbolPattern_t *pattern)
{
    return pattern ? pattern->progress : 0;
}


void tb_symbol_pattern_destroy(TbSymbolPattern_t *pattern)
{
    if (!pattern)
        return;

    TbSymbolBudget_t *account = pattern->account;
    size_t            bytes = pattern->bytes;
    free(pattern->prefix);
    free(pattern->text);
    free(pattern);
    (void)tb_symbol_budget_release(account, bytes);
}


bool tb_symbol_match_init(TbSymbolMatch_t *match, const TbSymbolPattern_t *pattern, uint64_t extent)
{
    if (!match || !tb_symbol_pattern_ready(pattern))
        return false;

    *match = (TbSymbolMatch_t) {
        .pattern     = pattern,
        .extent      = extent,
        .found       = !pattern->request.text.bytes,
        .rejected    = pattern->request.text.bytes > extent ||
                       (pattern->request.mode == TB_SYMBOL_MATCH_EXACT &&
                        pattern->request.text.bytes != extent),
        .initialized = true
    };

    return true;
}


TbSymbolOutcome_e tb_symbol_match_feed(TbSymbolMatch_t *match, TbSymbolMatchText_t input,
    unsigned max_steps, size_t *consumed)
{
    if (!match || !match->initialized || !consumed || !max_steps || max_steps > 256 ||
        (input.bytes && !input.data) || input.bytes > match->extent - match->seen) {
        return TB_SYMBOL_MALFORMED;
    }

    const TbSymbolPattern_t *pattern = match->pattern;
    size_t used = 0;
    for (unsigned i = 0; i < max_steps && used < input.bytes; ++i) {
        if (match->found || match->rejected) {
            ++used;
            ++match->seen;
            continue;
        }

        unsigned char byte = fold(input.data[used], pattern->request.ascii_insensitive);
        if (byte == pattern->text[match->matched]) {
            ++match->matched;
            ++used;
            ++match->seen;
            match->found = match->matched == pattern->request.text.bytes;
        } else if (pattern->request.mode == TB_SYMBOL_MATCH_SUBSTRING && match->matched) {
            match->matched = pattern->prefix[match->matched - 1];
        } else {
            match->rejected = pattern->request.mode != TB_SYMBOL_MATCH_SUBSTRING;
            ++used;
            ++match->seen;
        }
    }

    *consumed = used;

    return match->seen == match->extent ? TB_SYMBOL_SUCCESS : TB_SYMBOL_PENDING;
}


bool tb_symbol_match_result(const TbSymbolMatch_t *match, bool *matched)
{
    if (!match || !match->initialized || !matched || match->seen != match->extent)
        return false;

    *matched = match->found && !match->rejected;

    return true;
}
