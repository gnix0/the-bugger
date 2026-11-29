#include "symbol/index.h"

#include <stdlib.h>
#include <string.h>

typedef enum {
    INDEX_VALIDATE,
    INDEX_VALIDATE_SOURCES,
    INDEX_ALLOCATE,
    INDEX_COPY_ORIGIN,
    INDEX_COPY_RECORDS,
    INDEX_COPY_SOURCES,
    INDEX_SORT_IDENTITIES,
    INDEX_CHECK_IDENTITIES,
    INDEX_SORT_DISPLAY,
    INDEX_FINISHED
} IndexPhase_e;

struct tb_symbol_index {
    TbSymbolBudget_t      *account;
    TbSymbolIndexRequest_t request;
    TbSymbolIndexRecord_t *records;
    size_t                *order;
    unsigned char         *text;
    TbSymbolIndexSource_t *sources;
    size_t                 source_count;
    size_t                 source_used;
    size_t                 source_cursor;
    size_t                 comparing_source;
    size_t                 allocation;
    size_t                 text_bytes;
    size_t                 cursor;
    size_t                 field;
    size_t                 copied;
    size_t                 text_used;
    size_t                 heap_end;
    size_t                 heap_build;
    size_t                 heap_root;
    size_t                 heap_child;
    size_t                 comparing_left;
    size_t                 comparing_right;
    size_t                 comparing_offset;
    unsigned               comparing_field;
    unsigned               sift_phase;
    bool                   sifting;
    bool                   comparing;
    bool                   building;
    uint64_t               progress;
    IndexPhase_e           phase;
    TbSymbolOutcome_e      outcome;
};

static bool valid_text(TbSymbolIndexText_t field)
{
    return field.available ? !field.text.bytes || field.text.data : !field.text.bytes && !field.text.data;
}


TbSymbolIndex_t *tb_symbol_index_create(TbSymbolIndexRequest_t request, TbSymbolBudget_t *index_account)
{
    if (!index_account || !request.record_limit || request.count > request.record_limit ||
        (request.count && !request.records) || (request.origin_path.bytes && !request.origin_path.data) ||
        !request.capture.context || !request.capture.revision || !request.capture.content ||
        !request.capture.content_revision || !request.capture.slot ||
        (request.origin != TB_SYMBOL_COMPANION_ORIGIN_PRIMARY &&
         request.origin != TB_SYMBOL_COMPANION_ORIGIN_COMPANION)) {
        return NULL;
    }
    if (request.count > SIZE_MAX / (sizeof(TbSymbolIndexRecord_t) + sizeof(size_t)))
        return NULL;

    if (!tb_symbol_budget_reserve(index_account, sizeof(TbSymbolIndex_t)))
        return NULL;

    TbSymbolIndex_t *index = calloc(1, sizeof(*index));
    if (!index) {
        (void)tb_symbol_budget_release(index_account, sizeof(TbSymbolIndex_t));
        return NULL;
    }

    index->account      = index_account;
    index->request      = request;
    index->text_bytes   = request.origin_path.bytes;

    return index;
}


static void validate_record(TbSymbolIndex_t *index)
{
    if (index->cursor == index->request.count) {
        index->phase = INDEX_ALLOCATE;
        return;
    }

    const TbSymbolIndexRecord_t *record = &index->request.records[index->cursor];
    if (!tb_symbol_record_valid(&record->identity) ||
        record->identity.content_id != index->request.capture.content ||
        (record->kind != TB_SYMBOL_ENTITY_FUNCTION && record->kind != TB_SYMBOL_ENTITY_DATA) ||
        (record->role != TB_SYMBOL_ROLE_DEFINITION && record->role != TB_SYMBOL_ROLE_DECLARATION) ||
        (!record->has_line && record->line) || (!record->has_column && record->column) ||
        (record->source_count &&
         (!record->sources || record->fields[TB_SYMBOL_INDEX_SOURCE_PATH].available)) ||
        (!record->source_count && record->sources)) {
        index->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    for (unsigned field = 0; field < TB_SYMBOL_INDEX_FIELDS; ++field) {
        TbSymbolIndexText_t value = record->fields[field];
        if (!valid_text(value)) {
            index->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        if (value.text.bytes > SIZE_MAX - index->text_bytes) {
            index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        index->text_bytes += value.text.bytes;
    }
    if (record->source_count > UINT32_MAX || record->source_count > SIZE_MAX - index->source_count) {
        index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    index->source_count += record->source_count;
    index->source_cursor = 0;
    index->phase = INDEX_VALIDATE_SOURCES;
}


static void validate_source(TbSymbolIndex_t *index)
{
    const TbSymbolIndexRecord_t *record = &index->request.records[index->cursor];
    if (index->source_cursor == record->source_count) {
        ++index->cursor;
        index->phase = INDEX_VALIDATE;
        return;
    }

    const TbSymbolIndexSource_t *source = &record->sources[index->source_cursor++];
    if (!valid_text(source->path) || !source->path.available || !source->path.text.bytes ||
        !tb_symbol_record_valid(&source->owner) || source->owner.kind != TB_SYMBOL_RECORD_DIE ||
        source->owner.content_id != index->request.capture.content || source->derivation > 1 ||
        (!source->has_line && source->line) || (!source->has_column && source->column)) {
        index->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (source->path.text.bytes > SIZE_MAX - index->text_bytes) {
        index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    index->text_bytes += source->path.text.bytes;
}


static void allocate_inventory(TbSymbolIndex_t *index)
{
    size_t count = index->request.count;
    if (count > (SIZE_MAX - index->text_bytes) / (sizeof(*index->records) + sizeof(*index->order))) {
        index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    size_t bytes = index->text_bytes + count * (sizeof(*index->records) + sizeof(*index->order));
    if (index->source_count > (SIZE_MAX - bytes) / sizeof(*index->sources)) {
        index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    bytes += index->source_count * sizeof(*index->sources);
    if (!tb_symbol_budget_reserve(index->account, bytes)) {
        index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    index->allocation = bytes;

    if (count) {
        index->records = malloc(count * sizeof(*index->records));
        index->order   = malloc(count * sizeof(*index->order));
        if (!index->records || !index->order) {
            index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
    }
    if (index->source_count) {
        index->sources = malloc(index->source_count * sizeof(*index->sources));
        if (!index->sources) {
            index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
    }
    if (index->text_bytes) {
        index->text = malloc(index->text_bytes);
        if (!index->text) {
            index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
    }
    index->cursor = 0;
    index->phase = INDEX_COPY_ORIGIN;
}


static void copy_origin(TbSymbolIndex_t *index, size_t allowance)
{
    size_t left = index->request.origin_path.bytes - index->copied;
    size_t count = left < allowance ? left : allowance;
    if (count)
        memcpy(index->text + index->copied, index->request.origin_path.data + index->copied, count);
    index->copied += count;
    if (index->copied == index->request.origin_path.bytes) {
        index->text_used = index->copied;
        index->request.origin_path.data = index->request.origin_path.bytes ? index->text : NULL;
        index->copied = 0;
        index->phase = INDEX_COPY_RECORDS;
    }
}


static void begin_sort(TbSymbolIndex_t *index, IndexPhase_e phase)
{
    index->phase      = phase;
    index->heap_end   = index->request.count;
    index->heap_build = index->request.count / 2;
    index->building   = true;
    index->sifting    = false;
    index->comparing  = false;
}


static void copy_record(TbSymbolIndex_t *index, size_t allowance)
{
    if (index->cursor == index->request.count) {
        index->request.records = NULL;
        begin_sort(index, INDEX_SORT_IDENTITIES);
        return;
    }

    TbSymbolIndexRecord_t *record = &index->records[index->cursor];
    const TbSymbolIndexRecord_t *source = &index->request.records[index->cursor];
    if (!index->field && !index->copied) {
        *record = *source;
        index->order[index->cursor] = index->cursor;
    }
    TbSymbolIndexText_t *field = &record->fields[index->field];
    TbSymbolMatchText_t input = source->fields[index->field].text;
    size_t left = input.bytes - index->copied;
    size_t count = left < allowance ? left : allowance;
    if (count)
        memcpy(index->text + index->text_used + index->copied, input.data + index->copied, count);
    index->copied += count;
    if (index->copied == input.bytes) {
        field->text.data = input.bytes ? index->text + index->text_used : NULL;
        index->text_used += input.bytes;
        index->copied = 0;
        if (++index->field == TB_SYMBOL_INDEX_FIELDS) {
            index->field = 0;
            index->source_cursor = 0;
            index->phase = INDEX_COPY_SOURCES;
        }
    }
}


static void copy_source(TbSymbolIndex_t *index, size_t allowance)
{
    TbSymbolIndexRecord_t *record = &index->records[index->cursor];
    const TbSymbolIndexRecord_t *input = &index->request.records[index->cursor];
    if (index->source_cursor == input->source_count) {
        record->sources = input->source_count ? index->sources + index->source_used : NULL;
        if (input->source_count)
            record->fields[TB_SYMBOL_INDEX_SOURCE_PATH] = record->sources[0].path;
        index->source_used += input->source_count;
        ++index->cursor;
        index->phase = INDEX_COPY_RECORDS;
        return;
    }
    if (index->source_used > index->source_count ||
        index->source_cursor >= index->source_count - index->source_used) {
        index->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    const TbSymbolIndexSource_t *source = &input->sources[index->source_cursor];
    TbSymbolIndexSource_t *destination = &index->sources[index->source_used + index->source_cursor];
    if (!index->copied)
        *destination = *source;
    size_t remaining = source->path.text.bytes - index->copied;
    size_t bytes = remaining < allowance ? remaining : allowance;
    if (bytes)
        memcpy(index->text + index->text_used + index->copied, source->path.text.data + index->copied, bytes);
    index->copied += bytes;
    if (index->copied == source->path.text.bytes) {
        record->source_ambiguous |= source->ambiguous;
        destination->path.text.data = index->text + index->text_used;
        index->text_used += source->path.text.bytes;
        index->copied = 0;
        ++index->source_cursor;
    }
}


// NOLINTNEXTLINE(bugprone-easily-swappable-parameters) -- Ordered physical identity operands.
static int compare_id(TbSymbolRecordId_t left, TbSymbolRecordId_t right)
{
    uint64_t a[] = {
        left.content_id, left.kind, left.section_index, left.unit_offset, left.record_offset
    };
    uint64_t b[] = {
        right.content_id, right.kind, right.section_index, right.unit_offset, right.record_offset
    };
    for (unsigned i = 0; i < 5; ++i) {
        if (a[i] != b[i])
            return a[i] < b[i] ? -1 : 1;
    }

    return 0;
}


static TbSymbolIndexText_t display(const TbSymbolIndexRecord_t *record)
{
    if (record->fields[TB_SYMBOL_INDEX_QUALIFIED].available)
        return record->fields[TB_SYMBOL_INDEX_QUALIFIED];
    if (record->fields[TB_SYMBOL_INDEX_NAME].available)
        return record->fields[TB_SYMBOL_INDEX_NAME];

    return record->fields[TB_SYMBOL_INDEX_LINKAGE];
}


static int compare_coordinate(uint64_t left, uint64_t right, bool has_left, bool has_right)
{
    if (has_left != has_right)
        return has_left ? -1 : 1;

    return left == right ? 0 : left < right ? -1 : 1;
}


// NOLINTNEXTLINE(bugprone-easily-swappable-parameters) -- Heap operands and byte allowance.
static bool compare(TbSymbolIndex_t *index, size_t left, size_t right, size_t allowance, int *order)
{
    const TbSymbolIndexRecord_t *a = &index->records[index->order[left]];
    const TbSymbolIndexRecord_t *b = &index->records[index->order[right]];
    if (index->phase == INDEX_SORT_IDENTITIES) {
        *order = compare_id(a->identity, b->identity);
        return true;
    }
    if (!index->comparing) {
        index->comparing_left   = left;
        index->comparing_right  = right;
        index->comparing_offset = 0;
        index->comparing_field  = 0;
        index->comparing_source = 0;
        index->comparing        = true;
    }

    /* Heap positions cannot change while a full-field comparison is pending. */
    if (index->comparing_left != left || index->comparing_right != right) {
        index->outcome = TB_SYMBOL_OPERATIONAL_FAILURE;
        return false;
    }
    if (index->comparing_field < 2) {
        TbSymbolIndexText_t x = display(a);
        TbSymbolIndexText_t y = display(b);
        if (index->comparing_field) {
            size_t left_count = a->source_count ? a->source_count :
                a->fields[TB_SYMBOL_INDEX_SOURCE_PATH].available ? 1 : 0;
            size_t right_count = b->source_count ? b->source_count :
                b->fields[TB_SYMBOL_INDEX_SOURCE_PATH].available ? 1 : 0;
            if (index->comparing_source >= left_count || index->comparing_source >= right_count) {
                if (left_count != right_count) {
                    *order = !left_count ? 1 : !right_count ? -1 : left_count < right_count ? -1 : 1;
                    return true;
                }
                ++index->comparing_field;
                return false;
            }
            x = a->source_count ? a->sources[index->comparing_source].path :
                a->fields[TB_SYMBOL_INDEX_SOURCE_PATH];
            y = b->source_count ? b->sources[index->comparing_source].path :
                b->fields[TB_SYMBOL_INDEX_SOURCE_PATH];
        }
        if (x.available != y.available) {
            *order = x.available ? -1 : 1;
            return true;
        }
        size_t common = x.text.bytes < y.text.bytes ? x.text.bytes : y.text.bytes;
        size_t count = common - index->comparing_offset;
        if (count > allowance / 2)
            count = allowance / 2;
        if (count) {
            int value = memcmp(x.text.data + index->comparing_offset,
                y.text.data + index->comparing_offset, count);
            if (value) {
                *order = value < 0 ? -1 : 1;
                return true;
            }
        }
        index->comparing_offset += count;
        if (index->comparing_offset < common)
            return false;
        if (x.text.bytes != y.text.bytes) {
            *order = x.text.bytes < y.text.bytes ? -1 : 1;
            return true;
        }
        if (index->comparing_field)
            ++index->comparing_source;
        else
            ++index->comparing_field;
        index->comparing_offset = 0;
        return false;
    }

    *order = compare_coordinate(a->line, b->line, a->has_line, b->has_line);
    if (!*order)
        *order = compare_coordinate(a->column, b->column, a->has_column, b->has_column);
    if (!*order && a->kind != b->kind)
        *order = a->kind < b->kind ? -1 : 1;
    if (!*order)
        *order = compare_id(a->identity, b->identity);

    return true;
}


static void swap(TbSymbolIndex_t *index, size_t left, size_t right)
{
    size_t value = index->order[left];
    index->order[left]  = index->order[right];
    index->order[right] = value;
}


static void sorted(TbSymbolIndex_t *index)
{
    index->cursor = 1;
    if (index->phase == INDEX_SORT_IDENTITIES) {
        index->phase = INDEX_CHECK_IDENTITIES;
    } else {
        index->phase = INDEX_FINISHED;
        index->outcome = TB_SYMBOL_SUCCESS;
    }
}


static void sort_step(TbSymbolIndex_t *index, size_t allowance)
{
    if (!index->sifting) {
        if (index->building && index->heap_build) {
            index->heap_root = --index->heap_build;
        } else {
            index->building = false;
            if (index->heap_end < 2) {
                sorted(index);
                return;
            }
            swap(index, 0, --index->heap_end);
            index->heap_root = 0;
        }
        index->sift_phase = 0;
        index->sifting = true;
        return;
    }

    if (index->heap_end < 2 || index->heap_root > (index->heap_end - 2) / 2) {
        index->sifting = false;
        return;
    }
    if (!index->sift_phase) {
        index->heap_child = index->heap_root * 2 + 1;
        index->sift_phase = index->heap_child + 1 < index->heap_end ? 1 : 2;
        return;
    }

    int order;
    if (index->sift_phase == 1) {
        if (!compare(index, index->heap_child, index->heap_child + 1, allowance, &order))
            return;
        index->comparing = false;
        if (order < 0)
            ++index->heap_child;
        index->sift_phase = 2;
    } else {
        if (!compare(index, index->heap_root, index->heap_child, allowance, &order))
            return;
        index->comparing = false;
        if (order < 0) {
            swap(index, index->heap_root, index->heap_child);
            index->heap_root = index->heap_child;
            index->sift_phase = 0;
        } else {
            index->sifting = false;
        }
    }
}


TbSymbolOutcome_e tb_symbol_index_step(TbSymbolIndex_t *index, size_t max_bytes)
{
    if (!index || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_MALFORMED;
    if (index->outcome != TB_SYMBOL_PENDING)
        return index->outcome;
    if (index->progress == UINT64_MAX) {
        index->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return index->outcome;
    }
    ++index->progress;

    switch (index->phase) {
    case INDEX_VALIDATE:
        validate_record(index);
        break;
    case INDEX_VALIDATE_SOURCES:
        validate_source(index);
        break;
    case INDEX_COPY_SOURCES:
        copy_source(index, max_bytes);
        break;
    case INDEX_ALLOCATE:
        allocate_inventory(index);
        break;
    case INDEX_COPY_ORIGIN:
        copy_origin(index, max_bytes);
        break;
    case INDEX_COPY_RECORDS:
        copy_record(index, max_bytes);
        break;
    case INDEX_SORT_IDENTITIES:
    case INDEX_SORT_DISPLAY:
        sort_step(index, max_bytes);
        break;
    case INDEX_CHECK_IDENTITIES:
        if (index->cursor >= index->request.count) {
            begin_sort(index, INDEX_SORT_DISPLAY);
        } else if (!compare_id(index->records[index->order[index->cursor - 1]].identity,
                               index->records[index->order[index->cursor]].identity)) {
            index->outcome = TB_SYMBOL_MALFORMED;
        } else {
            ++index->cursor;
        }
        break;
    case INDEX_FINISHED:
        break;
    }

    return index->outcome;
}


bool tb_symbol_index_ready(const TbSymbolIndex_t *index)
{
    return index && index->outcome == TB_SYMBOL_SUCCESS;
}


size_t tb_symbol_index_count(const TbSymbolIndex_t *index)
{
    return tb_symbol_index_ready(index) ? index->request.count : 0;
}


bool tb_symbol_index_record(const TbSymbolIndex_t *index, size_t ordinal, TbSymbolIndexRecord_t *record)
{
    if (!tb_symbol_index_ready(index) || !record || ordinal >= index->request.count)
        return false;

    *record = index->records[index->order[ordinal]];

    return true;
}


bool tb_symbol_index_scope(const TbSymbolIndex_t *index, TbSymbolArtifactCapture_t *capture,
    TbSymbolCompanionOrigin_e *origin, TbSymbolMatchText_t *origin_path)
{
    if (!tb_symbol_index_ready(index) || !capture || !origin || !origin_path)
        return false;

    *capture     = index->request.capture;
    *origin      = index->request.origin;
    *origin_path = index->request.origin_path;

    return true;
}


uint64_t tb_symbol_index_progress(const TbSymbolIndex_t *index)
{
    return index ? index->progress : 0;
}


void tb_symbol_index_destroy(TbSymbolIndex_t *index)
{
    if (!index)
        return;

    TbSymbolBudget_t *account = index->account;
    size_t            bytes = index->allocation;
    free(index->sources);
    free(index->text);
    free(index->order);
    free(index->records);
    free(index);
    (void)tb_symbol_budget_release(account, bytes);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolIndex_t));
}
