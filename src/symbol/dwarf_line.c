#include "symbol/dwarf_line.h"

#include <elf.h>
#include <stdlib.h>

typedef enum {
    LINE_OPEN,
    LINE_PREFIX_REQUEST,
    LINE_READ,
    LINE_PREFIX,
    LINE_ALLOCATE,
    LINE_GROW_FILES,
    LINE_GROW_PROGRAM,
    LINE_FILES_REQUEST,
    LINE_FILES_FEED,
    LINE_PROGRAM_REQUEST,
    LINE_PROGRAM_FEED
} DwarfLinePhase_e;

struct tb_symbol_dwarf_line {
    TbSymbolDwarfLineRequest_t  request;
    TbSymbolBudget_t           *construction;
    TbSymbolFile_t             *reader;
    TbSymbolFileView_t          input;
    TbSymbolLineHeader_t        header;
    TbSymbolLineFiles_t         files;
    TbSymbolLine_t              program;
    void                       *arenas[4];
    size_t                      capacities[4];
    unsigned                    growing;
    TbSymbolDwarfLineView_t     view;
    TbSymbolDwarfLineFailure_t  failure;
    size_t                      allocation;
    size_t                      consumed;
    uint64_t                    cursor;
    uint64_t                    progress;
    DwarfLinePhase_e            phase;
    DwarfLinePhase_e            after_read;
    TbSymbolOutcome_e           status;
};

static void *reserve(TbSymbolDwarfLine_t *line, size_t count, size_t stride)
{
    if (!count || count > (SIZE_MAX - line->allocation) / stride)
        return NULL;

    size_t bytes = count * stride;
    if (!tb_symbol_budget_reserve(line->construction, bytes))
        return NULL;

    line->allocation += bytes;
    return calloc(count, stride);
}


TbSymbolDwarfLine_t *tb_symbol_dwarf_line_create(TbSymbolDwarfLineRequest_t request,
    TbSymbolBudget_t *construction)
{
    const TbSymbolSectionsView_t *directory = &request.directory;
    if (!construction || !directory->header || !directory->layout || !directory->entries ||
        directory->count != directory->layout->sections.count || !request.section ||
        request.section >= directory->count || request.descriptor < 0 ||
        !request.entries || !request.fields || !request.rows || !request.files ||
        directory->backing.bytes != request.reference.source.backing.bytes ||
        directory->backing.key.device != request.reference.source.backing.key.device ||
        directory->backing.key.inode != request.reference.source.backing.key.inode ||
        !tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfLine_t))) {
        return NULL;
    }

    TbSymbolDwarfLine_t *line = calloc(1, sizeof(*line));
    if (!line) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfLine_t));
        return NULL;
    }
    line->request      = request;
    line->construction = construction;
    line->status       = TB_SYMBOL_PENDING;

    return line;
}


static void open_reader(TbSymbolDwarfLine_t *line)
{
    TbSymbolElfSection_t section = line->request.directory.entries[line->request.section].header;
    if (section.type != SHT_PROGBITS || (section.flags & SHF_COMPRESSED)) {
        line->status = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    if (line->request.reference.line_offset >= section.bytes) {
        line->status = TB_SYMBOL_MALFORMED;
        return;
    }

    line->reader = tb_symbol_file_create(line->request.directory.backing, line->request.descriptor,
        line->construction);
    if (!line->reader) {
        line->status = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    line->phase = LINE_PREFIX_REQUEST;
}


static void request_bytes(TbSymbolDwarfLine_t *line, TbSymbolFileRange_t range,
    DwarfLinePhase_e next)
{
    const TbSymbolElfSection_t *section = &line->request.directory.entries[line->request.section].header;
    uint64_t offset;
    if (line->cursor >= range.offset || range.offset > section->bytes || !range.bytes ||
        !tb_symbol_add(section->offset, line->cursor, &offset)) {
        line->status = TB_SYMBOL_MALFORMED;
        return;
    }

    uint64_t remaining = range.offset - line->cursor;
    size_t bytes = remaining < range.bytes ? (size_t)remaining : range.bytes;
    if (!tb_symbol_file_request(line->reader, (TbSymbolFileRange_t) {
            .offset = offset,
            .bytes  = bytes
        })) {
        line->status = TB_SYMBOL_OPERATIONAL_FAILURE;
        return;
    }
    line->after_read = next;
    line->phase      = LINE_READ;
}


static bool read_bytes(TbSymbolDwarfLine_t *line, size_t max_bytes)
{
    uint64_t before = tb_symbol_file_progress(line->reader);
    TbSymbolOutcome_e status = tb_symbol_file_step(line->reader, max_bytes);
    if (status == TB_SYMBOL_PENDING)
        return before != tb_symbol_file_progress(line->reader);
    if (status != TB_SYMBOL_SUCCESS || !tb_symbol_file_view(line->reader, &line->input)) {
        line->failure.read = tb_symbol_file_failure(line->reader);
        line->status       = status == TB_SYMBOL_SUCCESS ? TB_SYMBOL_OPERATIONAL_FAILURE : status;
        return true;
    }
    line->consumed = 0;
    line->phase    = line->after_read;

    return true;
}


static void prefix(TbSymbolDwarfLine_t *line)
{
    uint64_t bytes = line->request.directory.entries[line->request.section].header.bytes;
    line->failure.header = tb_symbol_line_header((TbSymbolDwarfSpan_t) {
        .section_bytes = bytes,
        .unit_offset   = line->cursor,
        .byte_order    = line->request.directory.header->byte_order
    }, line->input.data, line->input.bytes, &line->header);
    if (line->failure.header != TB_SYMBOL_DWARF_OK) {
        line->status = line->failure.header == TB_SYMBOL_DWARF_UNSUPPORTED ?
            TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        return;
    }
    if (line->cursor != line->request.reference.line_offset) {
        if (line->header.extent.end_offset > line->request.reference.line_offset ||
            line->header.extent.end_offset <= line->cursor) {
            line->status = TB_SYMBOL_MALFORMED;
            return;
        }
        line->cursor = line->header.extent.end_offset;
        line->phase  = LINE_PREFIX_REQUEST;
        return;
    }
    line->phase = LINE_ALLOCATE;
}


static bool grow(TbSymbolDwarfLine_t *line, unsigned index)
{
    if (index >= 4)
        return false;

    size_t limits[] = {line->request.entries, line->request.fields, line->request.rows, line->request.files};
    size_t strides[] = {sizeof(TbSymbolLineEntry_t), sizeof(TbSymbolLineField_t),
        sizeof(TbSymbolLineRow_t), sizeof(TbSymbolLineFile_t)};
    size_t capacity = line->capacities[index];
    if (capacity >= limits[index])
        return false;

    size_t next = capacity ? capacity > limits[index] / 2 ? limits[index] : capacity * 2 :
        limits[index] < 8 ? limits[index] : 8;
    void *arena = reserve(line, next, strides[index]);
    if (!arena) {
        line->status = TB_SYMBOL_RESOURCE_FAILURE;
        return false;
    }
    free(line->arenas[index]);
    size_t old_bytes = capacity * strides[index];
    (void)tb_symbol_budget_release(line->construction, old_bytes);
    line->allocation -= old_bytes;
    line->arenas[index]     = arena;
    line->capacities[index] = next;

    return true;
}


static void init_files(TbSymbolDwarfLine_t *line)
{
    TbSymbolLineFilesStatus_e status = tb_symbol_line_files_init(&line->files, line->header,
        line->arenas[0], line->capacities[0], line->arenas[1], line->capacities[1]);
    if (status != TB_SYMBOL_LINE_FILES_PENDING) {
        line->status = status == TB_SYMBOL_LINE_FILES_UNSUPPORTED ?
            TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        return;
    }
    line->cursor = line->header.entries_offset;
    line->phase  = LINE_FILES_REQUEST;
}


static void allocate(TbSymbolDwarfLine_t *line)
{
    if (line->growing < 4) {
        if (!grow(line, line->growing++))
            line->status = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    init_files(line);
}


static void init_program(TbSymbolDwarfLine_t *line)
{
    TbSymbolLineStatus_e status = tb_symbol_line_init(&line->program, line->header,
        line->request.reference.unit.address_bytes, line->arenas[2], line->capacities[2],
        line->arenas[3], line->capacities[3]);
    if (status == TB_SYMBOL_LINE_COMPLETE) {
        (void)tb_symbol_line_view(&line->program, &line->view.program);
        line->view.reference = line->request.reference;
        line->status = TB_SYMBOL_SUCCESS;
        return;
    }
    if (status != TB_SYMBOL_LINE_PENDING) {
        line->status = status == TB_SYMBOL_LINE_UNSUPPORTED ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        return;
    }
    line->cursor = line->header.program_offset;
    line->phase  = LINE_PROGRAM_REQUEST;
}


static void grow_files(TbSymbolDwarfLine_t *line)
{
    bool first = grow(line, 0);
    if (line->status != TB_SYMBOL_PENDING)
        return;
    bool second = grow(line, 1);
    if (line->status != TB_SYMBOL_PENDING)
        return;
    if (!first && !second) {
        line->status = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    init_files(line);
}


static void grow_program(TbSymbolDwarfLine_t *line)
{
    if (!grow(line, line->failure.program.reason == TB_SYMBOL_LINE_ROWS ? 2 : 3)) {
        line->status = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    init_program(line);
}


static void files_feed(TbSymbolDwarfLine_t *line)
{
    size_t consumed = 0;
    TbSymbolLineFilesStatus_e status = tb_symbol_line_files_feed(&line->files,
        line->input.data + line->consumed, line->input.bytes - line->consumed, &consumed);
    line->cursor   += consumed;
    line->consumed += consumed;
    if (status == TB_SYMBOL_LINE_FILES_PENDING) {
        if (line->consumed == line->input.bytes && line->cursor < line->header.program_offset)
            line->phase = LINE_FILES_REQUEST;
        return;
    }
    if (status == TB_SYMBOL_LINE_FILES_RESOURCE) {
        line->phase = LINE_GROW_FILES;
        return;
    }
    if ((status != TB_SYMBOL_LINE_FILES_COMPLETE && status != TB_SYMBOL_LINE_FILES_PARTIAL) ||
        !tb_symbol_line_files_view(&line->files, &line->view.files)) {
        (void)tb_symbol_line_files_failure(&line->files, &line->failure.files);
        line->status = status == TB_SYMBOL_LINE_FILES_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE :
            status == TB_SYMBOL_LINE_FILES_UNSUPPORTED ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        return;
    }

    line->view.partial = status == TB_SYMBOL_LINE_FILES_PARTIAL;
    init_program(line);
}


static void program_feed(TbSymbolDwarfLine_t *line)
{
    size_t consumed = 0;
    TbSymbolLineStatus_e status = tb_symbol_line_feed(&line->program,
        line->input.data + line->consumed, line->input.bytes - line->consumed, &consumed);
    line->cursor   += consumed;
    line->consumed += consumed;
    if (status == TB_SYMBOL_LINE_PENDING) {
        if (line->consumed == line->input.bytes)
            line->phase = LINE_PROGRAM_REQUEST;
        return;
    }
    if (status != TB_SYMBOL_LINE_COMPLETE || !tb_symbol_line_view(&line->program, &line->view.program)) {
        (void)tb_symbol_line_failure(&line->program, &line->failure.program);
        if (status == TB_SYMBOL_LINE_RESOURCE && (line->failure.program.reason == TB_SYMBOL_LINE_ROWS ||
            line->failure.program.reason == TB_SYMBOL_LINE_FILES)) {
            line->phase = LINE_GROW_PROGRAM;
            return;
        }
        line->status = status == TB_SYMBOL_LINE_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE :
            status == TB_SYMBOL_LINE_UNSUPPORTED ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        return;
    }
    line->view.reference = line->request.reference;
    line->status         = TB_SYMBOL_SUCCESS;
}


TbSymbolOutcome_e tb_symbol_dwarf_line_step(TbSymbolDwarfLine_t *line, size_t max_bytes)
{
    if (!line || max_bytes < 64 || max_bytes > 65536)
        return TB_SYMBOL_OPERATIONAL_FAILURE;
    if (line->status != TB_SYMBOL_PENDING)
        return line->status;
    if (line->progress == UINT64_MAX) {
        line->status = TB_SYMBOL_RESOURCE_FAILURE;
        return line->status;
    }

    bool advanced = true;
    switch (line->phase) {
    case LINE_OPEN: open_reader(line); break;
    case LINE_PREFIX_REQUEST:
        request_bytes(line, (TbSymbolFileRange_t) {
            .offset = line->request.directory.entries[line->request.section].header.bytes,
            .bytes  = TB_SYMBOL_LINE_PREFIX_BYTES
        }, LINE_PREFIX);
        break;
    case LINE_READ: advanced = read_bytes(line, max_bytes); break;
    case LINE_PREFIX: prefix(line); break;
    case LINE_ALLOCATE: allocate(line); break;
    case LINE_GROW_FILES: grow_files(line); break;
    case LINE_GROW_PROGRAM: grow_program(line); break;
    case LINE_FILES_REQUEST:
        if (line->cursor == line->header.program_offset) {
            line->status = TB_SYMBOL_MALFORMED;
            break;
        }
        request_bytes(line, (TbSymbolFileRange_t) {
            .offset = line->header.program_offset,
            .bytes  = max_bytes
        }, LINE_FILES_FEED);
        break;
    case LINE_FILES_FEED: files_feed(line); break;
    case LINE_PROGRAM_REQUEST:
        if (line->cursor == line->header.extent.end_offset) {
            (void)tb_symbol_line_finish(&line->program);
            (void)tb_symbol_line_failure(&line->program, &line->failure.program);
            line->status = TB_SYMBOL_MALFORMED;
            break;
        }
        request_bytes(line, (TbSymbolFileRange_t) {
            .offset = line->header.extent.end_offset,
            .bytes  = max_bytes
        }, LINE_PROGRAM_FEED);
        break;
    case LINE_PROGRAM_FEED: program_feed(line); break;
    }
    if (advanced)
        ++line->progress;
    line->failure.offset = line->cursor;

    return line->status;
}


bool tb_symbol_dwarf_line_view(const TbSymbolDwarfLine_t *line, TbSymbolDwarfLineView_t *view)
{
    if (!line || !view || line->status != TB_SYMBOL_SUCCESS)
        return false;
    *view = line->view;

    return true;
}


TbSymbolDwarfLineFailure_t tb_symbol_dwarf_line_failure(const TbSymbolDwarfLine_t *line)
{
    return line ? line->failure : (TbSymbolDwarfLineFailure_t) {0};
}


uint64_t tb_symbol_dwarf_line_progress(const TbSymbolDwarfLine_t *line)
{
    return line ? line->progress : 0;
}


void tb_symbol_dwarf_line_destroy(TbSymbolDwarfLine_t *line)
{
    if (!line)
        return;

    tb_symbol_file_destroy(line->reader);
    tb_symbol_line_discard(&line->program);
    tb_symbol_line_files_discard(&line->files);
    for (unsigned i = 0; i < 4; ++i)
        free(line->arenas[i]);
    (void)tb_symbol_budget_release(line->construction, line->allocation + sizeof(*line));
    free(line);
}
