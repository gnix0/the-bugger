#include "symbol/search.h"

#include <stdlib.h>

typedef enum {
    SEARCH_RECORD,
    SEARCH_PATH,
    SEARCH_NAME,
    SEARCH_COLLECT
} SearchPhase_e;

struct tb_symbol_search {
    const TbSymbolIndex_t    *index;
    TbSymbolSearchRequest_t   request;
    TbSymbolBudget_t         *account;
    TbSymbolSearchHit_t      *hits;
    TbSymbolIndexRecord_t     record;
    TbSymbolMatch_t           matcher;
    TbSymbolMatchText_t       input;
    size_t                    cursor;
    size_t                    count;
    size_t                    total;
    size_t                    bytes;
    size_t                    source_cursor;
    unsigned                  field;
    unsigned                  matched_fields;
    bool                      matching;
    uint64_t                  progress;
    TbSymbolCompanionOrigin_e origin;
    SearchPhase_e             phase;
    TbSymbolOutcome_e         outcome;
};

void tb_symbol_search_defaults(TbSymbolSearchRequest_t *request)
{
    if (!request)
        return;

    *request = (TbSymbolSearchRequest_t) {
        .kinds      = (unsigned)TB_SYMBOL_SEARCH_FUNCTION | (unsigned)TB_SYMBOL_SEARCH_DATA,
        .roles      = TB_SYMBOL_SEARCH_DEFINITION,
        .provenance = TB_SYMBOL_SEARCH_DWARF,
        .origins    = (unsigned)TB_SYMBOL_SEARCH_PRIMARY | (unsigned)TB_SYMBOL_SEARCH_COMPANION
    };
}


TbSymbolSearch_t *tb_symbol_search_create(const TbSymbolIndex_t *index,
    TbSymbolSearchRequest_t request, TbSymbolBudget_t *account)
{
    if (!account || !tb_symbol_index_ready(index) || !tb_symbol_pattern_ready(request.name) ||
        (request.source_path && !tb_symbol_pattern_ready(request.source_path)) ||
        (request.kinds & ~3U) || (request.roles & ~3U) ||
        (request.provenance & ~7U) || (request.origins & ~3U)) {
        return NULL;
    }

    size_t total = tb_symbol_index_count(index);
    if (total > (SIZE_MAX - sizeof(TbSymbolSearch_t)) / sizeof(TbSymbolSearchHit_t))
        return NULL;
    size_t bytes = sizeof(TbSymbolSearch_t) + total * sizeof(TbSymbolSearchHit_t);
    if (!tb_symbol_budget_reserve(account, bytes))
        return NULL;

    TbSymbolSearch_t *search = calloc(1, sizeof(*search));
    if (!search)
        goto failed;
    if (total) {
        search->hits = malloc(total * sizeof(*search->hits));
        if (!search->hits)
            goto failed;
    }
    TbSymbolArtifactCapture_t capture;
    TbSymbolMatchText_t       origin_path;
    (void)tb_symbol_index_scope(index, &capture, &search->origin, &origin_path);
    search->index   = index;
    search->request = request;
    search->account = account;
    search->total   = total;
    search->bytes   = bytes;

    return search;

failed:
    free(search);
    (void)tb_symbol_budget_release(account, bytes);

    return NULL;
}


static bool selected(const TbSymbolSearch_t *search)
{
    const TbSymbolIndexRecord_t *record = &search->record;
    unsigned kind = record->kind == TB_SYMBOL_ENTITY_FUNCTION ? TB_SYMBOL_SEARCH_FUNCTION :
                                                               TB_SYMBOL_SEARCH_DATA;
    unsigned role = record->role == TB_SYMBOL_ROLE_DEFINITION ? TB_SYMBOL_SEARCH_DEFINITION :
                                                               TB_SYMBOL_SEARCH_DECLARATION;
    unsigned provenance = record->identity.kind == TB_SYMBOL_RECORD_DIE ? TB_SYMBOL_SEARCH_DWARF :
        record->identity.kind == TB_SYMBOL_RECORD_SYMTAB ? TB_SYMBOL_SEARCH_SYMTAB : TB_SYMBOL_SEARCH_DYNSYM;
    unsigned origin = search->origin == TB_SYMBOL_COMPANION_ORIGIN_PRIMARY ? TB_SYMBOL_SEARCH_PRIMARY :
                                                                          TB_SYMBOL_SEARCH_COMPANION;

    return (kind & search->request.kinds) && (role & search->request.roles) &&
           (provenance & search->request.provenance) && (origin & search->request.origins);
}


static void next_record(TbSymbolSearch_t *search)
{
    ++search->cursor;
    search->phase = SEARCH_RECORD;
}


static void select_record(TbSymbolSearch_t *search)
{
    if (search->cursor == search->total) {
        search->outcome = TB_SYMBOL_SUCCESS;
        return;
    }
    if (!tb_symbol_index_record(search->index, search->cursor, &search->record)) {
        search->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        return;
    }
    if (!selected(search)) {
        next_record(search);
        return;
    }

    search->field = 0;
    search->source_cursor = 0;
    search->matched_fields = 0;
    search->matching = false;
    search->phase = search->request.source_path ? SEARCH_PATH : SEARCH_NAME;
}


static void field_step(TbSymbolSearch_t *search)
{
    if (search->phase == SEARCH_NAME && search->field == TB_SYMBOL_INDEX_SOURCE_PATH) {
        search->phase = SEARCH_COLLECT;
        return;
    }
    bool path = search->phase == SEARCH_PATH;
    unsigned field = path ? TB_SYMBOL_INDEX_SOURCE_PATH : search->field;
    TbSymbolIndexText_t value = search->record.fields[field];
    if (path && search->record.source_count) {
        if (search->source_cursor >= search->record.source_count) {
            next_record(search);
            return;
        }
        value = search->record.sources[search->source_cursor].path;
    }
    if (!value.available) {
        if (path)
            next_record(search);
        else
            ++search->field;
        return;
    }

    const TbSymbolPattern_t *pattern = path ? search->request.source_path : search->request.name;
    if (!search->matching) {
        if (!tb_symbol_match_init(&search->matcher, pattern, value.text.bytes)) {
            search->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
            return;
        }
        search->input = value.text;
        search->matching = true;
        return;
    }
    size_t used;
    TbSymbolOutcome_e outcome = tb_symbol_match_feed(&search->matcher, search->input, 1, &used);
    if (outcome != TB_SYMBOL_PENDING && outcome != TB_SYMBOL_SUCCESS) {
        search->outcome = outcome;
        return;
    }
    if (used)
        search->input.data += used;
    search->input.bytes -= used;
    if (outcome == TB_SYMBOL_PENDING)
        return;

    bool matched;
    if (!tb_symbol_match_result(&search->matcher, &matched)) {
        search->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        return;
    }
    search->matching = false;
    if (path) {
        if (matched)
            search->phase = SEARCH_NAME;
        else if (search->record.source_count)
            ++search->source_cursor;
        else
            next_record(search);
    } else {
        if (matched)
            search->matched_fields |= 1U << search->field;
        ++search->field;
    }
}


TbSymbolOutcome_e tb_symbol_search_step(TbSymbolSearch_t *search, unsigned max_steps)
{
    if (!search || !max_steps || max_steps > 256)
        return TB_SYMBOL_MALFORMED;

    for (unsigned i = 0; i < max_steps && search->outcome == TB_SYMBOL_PENDING; ++i) {
        if (search->progress == UINT64_MAX) {
            search->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            break;
        }
        ++search->progress;
        switch (search->phase) {
        case SEARCH_RECORD:
            select_record(search);
            break;
        case SEARCH_PATH:
        case SEARCH_NAME:
            field_step(search);
            break;
        case SEARCH_COLLECT:
            if (search->matched_fields || tb_symbol_pattern_empty(search->request.name)) {
                search->hits[search->count++] = (TbSymbolSearchHit_t) {
                    .ordinal        = search->cursor,
                    .matched_fields = search->matched_fields
                };
            }
            next_record(search);
            break;
        }
    }

    return search->outcome;
}


bool tb_symbol_search_ready(const TbSymbolSearch_t *search)
{
    return search && search->outcome == TB_SYMBOL_SUCCESS;
}


size_t tb_symbol_search_count(const TbSymbolSearch_t *search)
{
    return tb_symbol_search_ready(search) ? search->count : 0;
}


bool tb_symbol_search_hit(const TbSymbolSearch_t *search, size_t ordinal, TbSymbolSearchHit_t *hit)
{
    if (!tb_symbol_search_ready(search) || !hit || ordinal >= search->count)
        return false;

    *hit = search->hits[ordinal];

    return true;
}


bool tb_symbol_search_record(const TbSymbolSearch_t *search, size_t ordinal,
    TbSymbolIndexRecord_t *record, unsigned *matched_fields)
{
    TbSymbolSearchHit_t hit;
    if (!record || !matched_fields || !tb_symbol_search_hit(search, ordinal, &hit) ||
        !tb_symbol_index_record(search->index, hit.ordinal, record)) {
        return false;
    }

    *matched_fields = hit.matched_fields;

    return true;
}


bool tb_symbol_search_scope(const TbSymbolSearch_t *search, TbSymbolArtifactCapture_t *capture,
    TbSymbolCompanionOrigin_e *origin, TbSymbolMatchText_t *origin_path)
{
    return tb_symbol_search_ready(search) && tb_symbol_index_scope(search->index, capture, origin, origin_path);
}


bool tb_symbol_search_cancel(TbSymbolSearch_t *search)
{
    if (!search || search->outcome != TB_SYMBOL_PENDING)
        return false;

    search->outcome = TB_SYMBOL_CANCELLED;

    return true;
}


uint64_t tb_symbol_search_progress(const TbSymbolSearch_t *search)
{
    return search ? search->progress : 0;
}


void tb_symbol_search_destroy(TbSymbolSearch_t *search)
{
    if (!search)
        return;

    TbSymbolBudget_t *account = search->account;
    size_t            bytes = search->bytes;
    free(search->hits);
    free(search);
    (void)tb_symbol_budget_release(account, bytes);
}
