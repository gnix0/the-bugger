#ifndef THE_BUGGER_SYMBOL_DWARF_LINE_H
#define THE_BUGGER_SYMBOL_DWARF_LINE_H

#include "symbol/line_files.h"
#include "symbol/line_reference.h"
#include "symbol/sections.h"

typedef struct tb_symbol_dwarf_line TbSymbolDwarfLine_t;

typedef struct {
    TbSymbolSectionsView_t       directory;
    TbSymbolLineReferenceView_t  reference;
    uint64_t                     section;
    int                          descriptor;
    size_t                       entries;
    size_t                       fields;
    size_t                       rows;
    size_t                       files;
} TbSymbolDwarfLineRequest_t;

typedef struct {
    TbSymbolLineReferenceView_t  reference;
    TbSymbolLineFilesView_t      files;
    TbSymbolLineView_t           program;
    bool                         partial;
} TbSymbolDwarfLineView_t;

typedef struct {
    TbSymbolFileFailure_t       read;
    TbSymbolDwarfStatus_e       header;
    TbSymbolLineFilesFailure_t  files;
    TbSymbolLineFailure_t       program;
    uint64_t                    offset;
} TbSymbolDwarfLineFailure_t;

/* Explicit retained same-content section and direct CU stmt_list evidence only.
 * Scan contribution framing from section start; never parse an interior offset
 * as an independent table. The selected full prologue and program are validated.
 * Arenas grow within positive ceilings; replacement peaks remain charged.
 * A private growth reparse uses the same frozen bytes and operation deadline.
 * Required ceilings/account are explicit; composed defaults are supplied by policy.
 * Borrow the complete directory/reference/descriptor lease through destruction. */
TbSymbolDwarfLine_t *tb_symbol_dwarf_line_create(TbSymbolDwarfLineRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded reader, feed or state transition; max_bytes 64..65536, feeds <=256.
 * Outer owner supplies cancellation, revisions, interests and absolute deadlines. */
TbSymbolOutcome_e tb_symbol_dwarf_line_step(TbSymbolDwarfLine_t *line, size_t max_bytes);
bool tb_symbol_dwarf_line_view(const TbSymbolDwarfLine_t *line, TbSymbolDwarfLineView_t *view);
TbSymbolDwarfLineFailure_t tb_symbol_dwarf_line_failure(const TbSymbolDwarfLine_t *line);
uint64_t tb_symbol_dwarf_line_progress(const TbSymbolDwarfLine_t *line);
void tb_symbol_dwarf_line_destroy(TbSymbolDwarfLine_t *line);

#endif // THE_BUGGER_SYMBOL_DWARF_LINE_H
