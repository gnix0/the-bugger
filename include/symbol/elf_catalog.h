#ifndef THE_BUGGER_SYMBOL_ELF_CATALOG_H
#define THE_BUGGER_SYMBOL_ELF_CATALOG_H

#include "symbol/search.h"
#include "symbol/symbols.h"

typedef struct tb_symbol_elf_catalog TbSymbolElfCatalog_t;

typedef struct {
    TbSymbolArtifactCapture_t capture;
    TbSymbolSectionsView_t    directory;
    TbSymbolCompanionOrigin_e origin;
    TbSymbolMatchText_t       origin_path;
    int                       descriptor;
    unsigned                  provenance;
    size_t                    entry_limit;
} TbSymbolElfCatalogRequest_t;

typedef struct {
    TbSymbolBudget_t *construction;
    TbSymbolBudget_t *index;
} TbSymbolElfCatalogBudgets_t;

typedef struct {
    uint64_t selected_tables;
    uint64_t validated_tables;
    uint64_t unsupported_tables;
    uint64_t raw_entries;
    uint64_t definitions;
    uint64_t tls_definitions;
    uint64_t undefined_entries;
    uint64_t special_entries;
    uint64_t untyped_entries;
    uint64_t other_entries;
    uint64_t unsupported_entries;
} TbSymbolElfCatalogCoverage_t;

typedef enum {
    TB_SYMBOL_ELF_CATALOG_NONE,
    TB_SYMBOL_ELF_CATALOG_TABLE,
    TB_SYMBOL_ELF_CATALOG_SYMBOLS,
    TB_SYMBOL_ELF_CATALOG_RESOURCE,
    TB_SYMBOL_ELF_CATALOG_NAME,
    TB_SYMBOL_ELF_CATALOG_INDEX
} TbSymbolElfCatalogFailure_e;

/* For a failure, section/entry identify the physical table/entry when applicable;
 * UINT64_MAX means unavailable. NONE supplies no diagnostic coordinates. */
typedef struct {
    TbSymbolElfCatalogFailure_e reason;
    uint64_t                    section;
    uint64_t                    entry;
    TbSymbolSymbolsFailure_t    symbols;
    TbSymbolFileFailure_t       read;
} TbSymbolElfCatalogFailure_t;

/* Helper-local producer over a complete validated directory and exact frozen
 * backing. Borrows directory, descriptor, origin and their dependency leases
 * unchanged through completion/discard. Capture must match directory backing;
 * the enclosing owner establishes actual context/content identity and currency.
 * Explicit positive SYMTAB/DYNSYM mask only (search provenance bits); no default
 * ELF fallback, filesystem discovery, pathname reopen or GDB query. entry_limit
 * bounds all framed selected raw entries, before filtering, not just results.
 * Required construction/index accounts and entry limit are explicit; policy supplies
 * bounded composed defaults. All arrays use actual preflight counts, never the configured ceiling. */
TbSymbolElfCatalog_t *tb_symbol_elf_catalog_create(TbSymbolElfCatalogRequest_t request,
    TbSymbolElfCatalogBudgets_t budgets);
/* One bounded directory, decoder, record, reader, copy or index action;
 * max_bytes is 64..65536. Invalid calls preserve state. Outer job owns deadlines,
 * cancellation, progress watchdogs and captured revisions. Supported ordinary
 * FUNC/OBJECT/TLS definitions include unnamed and local entries. Raw ELF names
 * populate LINKAGE only; no demangling, source paths or language names inferred.
 * TLS remains metadata with unsupported runtime actions. ELF type/binding does
 * not prove language locality, code/storage footprint or address authority. */
TbSymbolOutcome_e tb_symbol_elf_catalog_step(TbSymbolElfCatalog_t *catalog, size_t max_bytes);
/* Complete scope only. Safely framed unavailable tables and unsupported entries
 * report coverage gaps; malformed required supported data fails the whole build.
 * raw_entries counts only completely validated tables, including null entries.
 * Its partition is definitions + undefined + special + untyped + other +
 * unsupported entries. tls_definitions is a subset of definitions. Other means
 * SECTION/FILE entries; untyped means ordinary NOTYPE entries. These counts do
 * not establish DWARF or artifact-wide completeness or independent evidence. */
bool tb_symbol_elf_catalog_coverage(const TbSymbolElfCatalog_t *catalog,
    TbSymbolElfCatalogCoverage_t *coverage);
/* SUCCESS only, once: transfer index ownership to caller. Its required index
 * account must outlive it. All temporary arrays/readers have already retired;
 * retained index text does not borrow directory, descriptor or provider scratch.
 * No evidence/authority lease transfers with this reconstructible metadata. */
TbSymbolIndex_t *tb_symbol_elf_catalog_take_index(TbSymbolElfCatalog_t *catalog);
TbSymbolElfCatalogFailure_t tb_symbol_elf_catalog_failure(const TbSymbolElfCatalog_t *catalog);
bool tb_symbol_elf_catalog_cancel(TbSymbolElfCatalog_t *catalog);
uint64_t tb_symbol_elf_catalog_progress(const TbSymbolElfCatalog_t *catalog);
void tb_symbol_elf_catalog_destroy(TbSymbolElfCatalog_t *catalog);

#endif // THE_BUGGER_SYMBOL_ELF_CATALOG_H
