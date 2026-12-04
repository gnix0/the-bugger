#ifndef THE_BUGGER_SYMBOL_DWARF_PROVENANCE_H
#define THE_BUGGER_SYMBOL_DWARF_PROVENANCE_H

#include "symbol/dwarf_line.h"
#include "symbol/dwarf_names.h"
#include "symbol/source_context.h"
#include "symbol/source_prepare.h"

typedef struct tb_symbol_dwarf_provenance TbSymbolDwarfProvenance_t;

typedef struct {
    TbSymbolDwarfNamesRequest_t  metadata;
    uint64_t                     line_section;
    size_t                       line_entries;
    size_t                       line_fields;
    size_t                       line_rows;
    size_t                       line_files;
    size_t                       path_bytes;
    TbSymbolSourcePathText_t     image_directory;
} TbSymbolDwarfProvenanceRequest_t;

typedef enum {
    TB_SYMBOL_PROVENANCE_PENDING,
    TB_SYMBOL_PROVENANCE_READY,
    TB_SYMBOL_PROVENANCE_PARTIAL,
    TB_SYMBOL_PROVENANCE_ABSENT,
    TB_SYMBOL_PROVENANCE_CONFLICT,
    TB_SYMBOL_PROVENANCE_DEPENDENCY,
    TB_SYMBOL_PROVENANCE_UNSUPPORTED,
    TB_SYMBOL_PROVENANCE_MALFORMED,
    TB_SYMBOL_PROVENANCE_RESOURCE,
    TB_SYMBOL_PROVENANCE_OPERATIONAL,
    TB_SYMBOL_PROVENANCE_INVALID,
    TB_SYMBOL_PROVENANCE_CANCELLED
} TbSymbolDwarfProvenanceStatus_e;

typedef struct {
    TbSymbolConstantView_t    value;
    TbSymbolConstantStatus_e  status;
    size_t                    node;
    bool                      owner;
} TbSymbolDwarfCoordinateFact_t;

typedef struct {
    TbSymbolReferenceTarget_t        owner;
    TbSymbolSourceCoordinates_t      coordinates;
    TbSymbolSourcePrepareStatus_e    coordinate_status;
    TbSymbolSourceFileView_t         file;
    TbSymbolSourceContextView_t      context;
    TbSymbolDwarfProvenanceStatus_e  status;
    bool                             file_available;
    bool                             context_available;
    bool                             partial;
} TbSymbolDwarfProvenanceCandidate_t;

typedef struct {
    TbSymbolArtifactCapture_t            capture;
    TbSymbolReferenceTarget_t            selected;
    TbSymbolGraphView_t                  graph;
    const TbSymbolDwarfCoordinateFact_t *facts;
    const TbSymbolInheritSlot_t         *slots;
    size_t                               nodes;
    size_t                               candidates;
} TbSymbolDwarfProvenanceView_t;

typedef enum {
    TB_SYMBOL_PROVENANCE_NONE,
    TB_SYMBOL_PROVENANCE_ALLOCATION,
    TB_SYMBOL_PROVENANCE_OWNERS,
    TB_SYMBOL_PROVENANCE_LOOKUP,
    TB_SYMBOL_PROVENANCE_CONSTANT,
    TB_SYMBOL_PROVENANCE_LINE_REFERENCE,
    TB_SYMBOL_PROVENANCE_LINE_TABLE,
    TB_SYMBOL_PROVENANCE_TEXT,
    TB_SYMBOL_PROVENANCE_PATH,
    TB_SYMBOL_PROVENANCE_CONTEXT,
    TB_SYMBOL_PROVENANCE_PROGRESS
} TbSymbolDwarfProvenanceStage_e;

typedef struct {
    TbSymbolDwarfProvenanceStage_e  stage;
    TbSymbolReferenceStatus_e       lookup;
    TbSymbolInheritFailure_t        inheritance;
    TbSymbolAttributeResult_t       attribute;
    TbSymbolDwarfLineFailure_t      line;
    TbSymbolTextFailure_t           text;
    TbSymbolStringFailure_t         string;
    TbSymbolFileFailure_t           read;
    size_t                          node;
    unsigned                        field;
} TbSymbolDwarfProvenanceFailure_t;

/* Compose declaration provenance over an exact ready semantic graph and ready
 * source inventories. Borrow these owners, directory, frozen descriptor and
 * explicit shared string/line roles unchanged through bounded discard. Relative
 * compilation contexts require the supplied captured absolute image directory;
 * no cwd/path reopening/discovery is performed. This metadata producer applies
 * no source substitution rules, opens no source file and grants no action.
 * All positive limits/account are explicit; policy supplies composed defaults.
 * metadata.text_bytes bounds aggregate complete text per candidate, path_bytes
 * includes each path terminator. image_directory is borrowed unchanged. */
TbSymbolDwarfProvenance_t *tb_symbol_dwarf_provenance_create(TbSymbolDwarfProvenanceRequest_t request,
    TbSymbolBudget_t *construction);
/* One bounded primitive, lookup, allocation or copy action, 64..65536 bytes.
 * Metadata children inspect at most 256 steps. Interrupted reads alone do not
 * advance progress. Outer owner retains request identity, revisions and deadlines. */
TbSymbolDwarfProvenanceStatus_e tb_symbol_dwarf_provenance_step(TbSymbolDwarfProvenance_t *provenance,
    size_t max_bytes);
/* READY/PARTIAL/ABSENT only, after all coordinate scopes and candidates finish.
 * Each field owns graph.count slots: field order FILE, LINE, COLUMN. Facts use
 * the same field-major node coordinates; numeric value is valid only for FOUND.
 * Preserve all distinct physical owners
 * even when values agree. Non-owner slots make no numeric claim. Multiple file
 * owners remain separate candidates; source selection must never pick the first.
 * Matching coordinate values alone do not collapse identities or validate paths. */
bool tb_symbol_dwarf_provenance_view(const TbSymbolDwarfProvenance_t *provenance,
    TbSymbolDwarfProvenanceView_t *view);
bool tb_symbol_dwarf_provenance_candidate(const TbSymbolDwarfProvenance_t *provenance, size_t index,
    TbSymbolDwarfProvenanceCandidate_t *candidate);
/* Complete exact candidate's borrowed line table. Retain this producer and all
 * inputs unchanged through use; no new decoding, allocation or action proof.
 * Missing/partial tables never become complete compiled-location inventories. */
bool tb_symbol_dwarf_provenance_program(const TbSymbolDwarfProvenance_t *provenance, size_t index,
    TbSymbolDwarfLineView_t *program);
TbSymbolDwarfProvenanceFailure_t tb_symbol_dwarf_provenance_failure(
    const TbSymbolDwarfProvenance_t *provenance);
bool tb_symbol_dwarf_provenance_cancel(TbSymbolDwarfProvenance_t *provenance);
uint64_t tb_symbol_dwarf_provenance_progress(const TbSymbolDwarfProvenance_t *provenance);
/* Revokes getters first; destroys at most one candidate per call, with its
 * borrowers retired before text/path/line ownership. False retains accounting. */
bool tb_symbol_dwarf_provenance_discard(TbSymbolDwarfProvenance_t *provenance);

#endif // THE_BUGGER_SYMBOL_DWARF_PROVENANCE_H
