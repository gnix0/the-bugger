#ifndef THE_BUGGER_SYMBOL_DWARF_NAMES_H
#define THE_BUGGER_SYMBOL_DWARF_NAMES_H

#include "symbol/dwarf_semantics.h"
#include "symbol/index.h"
#include "symbol/qualified.h"

typedef struct tb_symbol_dwarf_names TbSymbolDwarfNames_t;

typedef struct {
    const TbSymbolDwarfSources_t   *sources;
    const TbSymbolDwarfSemantics_t *semantics;
    TbSymbolSectionsView_t          directory;
    uint64_t                       string_section;
    uint64_t                       line_string_section;
    uint64_t                       offset_section;
    int                            descriptor;
    size_t                         text_bytes;
} TbSymbolDwarfNamesRequest_t;

typedef enum {
    TB_SYMBOL_DWARF_NAMES_PENDING,
    TB_SYMBOL_DWARF_NAMES_READY,
    TB_SYMBOL_DWARF_NAMES_PARTIAL,
    TB_SYMBOL_DWARF_NAMES_DEPENDENCY,
    TB_SYMBOL_DWARF_NAMES_UNSUPPORTED,
    TB_SYMBOL_DWARF_NAMES_CONFLICT,
    TB_SYMBOL_DWARF_NAMES_MALFORMED,
    TB_SYMBOL_DWARF_NAMES_RESOURCE,
    TB_SYMBOL_DWARF_NAMES_OPERATIONAL,
    TB_SYMBOL_DWARF_NAMES_INVALID,
    TB_SYMBOL_DWARF_NAMES_CANCELLED
} TbSymbolDwarfNamesStatus_e;

typedef enum {
    TB_SYMBOL_DWARF_NAMES_NONE,
    TB_SYMBOL_DWARF_NAMES_ALLOCATION,
    TB_SYMBOL_DWARF_NAMES_SOURCE,
    TB_SYMBOL_DWARF_NAMES_TEXT,
    TB_SYMBOL_DWARF_NAMES_QUALIFICATION,
    TB_SYMBOL_DWARF_NAMES_LANGUAGE,
    TB_SYMBOL_DWARF_NAMES_RECIPE,
    TB_SYMBOL_DWARF_NAMES_READ,
    TB_SYMBOL_DWARF_NAMES_PROGRESS
} TbSymbolDwarfNamesStage_e;

typedef struct {
    TbSymbolDwarfNamesStage_e       stage;
    TbSymbolReferenceTarget_t       record;
    TbSymbolReferenceStatus_e       lookup;
    TbSymbolInheritedTextStatus_e   text_status;
    TbSymbolInheritedTextFailure_t  text;
    TbSymbolQualifiedStatus_e       qualification_status;
    TbSymbolQualifiedFailure_t      qualification;
    TbSymbolConstantStatus_e        language_status;
    TbSymbolAttributeResult_t       language;
    TbSymbolFileFailure_t           read;
    size_t                         slot;
} TbSymbolDwarfNamesFailure_t;

typedef struct {
    TbSymbolArtifactCapture_t    capture;
    TbSymbolReferenceTarget_t    selected;
    TbSymbolIndexText_t          name;
    TbSymbolIndexText_t          qualified;
    TbSymbolIndexText_t          linkage;
    TbSymbolInheritedTextView_t  name_provenance;
    TbSymbolInheritedTextView_t  linkage_provenance;
    TbSymbolQualifiedStatus_e    qualification_status;
    TbSymbolQualifiedView_t      qualification;
    TbSymbolQualifiedFailure_t   qualification_failure;
} TbSymbolDwarfNamesView_t;

/* Helper-local name composition over a completed semantic context and the exact
 * same ready captured sources. Borrow both owners, the directory and frozen
 * descriptor/content lease unchanged through bounded discard. Caller establishes
 * that the explicit shared string/line-string/offset section roles apply to every
 * required unit; UINT64_MAX means unavailable, never a discovery request. No
 * per-unit role substitution, source reopen, demangling or runtime operation.
 * Constructor allocates state only. Required account and positive aggregate full
 * text-byte ceiling are explicit; policy supplies a bounded composed profile. All state, adopted
 * facts, child scratch and simultaneous full-name storage remain charged. */
TbSymbolDwarfNames_t *tb_symbol_dwarf_names_create(TbSymbolDwarfNamesRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded child, lookup, adoption, recipe or copy action; 64..65536 bytes.
 * Reader stalls do not advance meaningful progress. Outer job retains deadlines,
 * request/consumer identity, cancellation and captured-revision checks. */
TbSymbolDwarfNamesStatus_e tb_symbol_dwarf_names_step(TbSymbolDwarfNames_t *names, size_t max_bytes);
/* READY/PARTIAL only, immutable borrowed results through discard. Complete raw
 * name/linkage bytes and validated :: qualification use independent availability;
 * an available empty string differs from absence. PARTIAL means an unsupported
 * qualification profile with independently valid ordinary/linkage fields.
 * UNNAMED qualification remains explicit, not a fabricated name. Conflicts,
 * malformed data, missing dependencies and reader/resource failures expose no
 * prefix. Value representatives never become canonical physical identities.
 * No signature, Source/runtime correspondence or action authority follows. */
bool tb_symbol_dwarf_names_view(const TbSymbolDwarfNames_t *names, TbSymbolDwarfNamesView_t *view);
/* Stage selects meaningful nested failure fields. NONE supplies no failure claim. */
TbSymbolDwarfNamesFailure_t tb_symbol_dwarf_names_failure(const TbSymbolDwarfNames_t *names);
bool tb_symbol_dwarf_names_cancel(TbSymbolDwarfNames_t *names);
uint64_t tb_symbol_dwarf_names_progress(const TbSymbolDwarfNames_t *names);
/* Caller retires borrowed results first. Revokes getters immediately, then frees
 * qualifier borrowers before adopted facts and at most one slot per call. False
 * retains ownership and requires more calls; true consumes the owner. Reclaiming
 * this cache does not invalidate independent frontend evidence. */
bool tb_symbol_dwarf_names_discard(TbSymbolDwarfNames_t *names);

#endif // THE_BUGGER_SYMBOL_DWARF_NAMES_H
