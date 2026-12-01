#ifndef THE_BUGGER_SYMBOL_DISCOVERY_H
#define THE_BUGGER_SYMBOL_DISCOVERY_H

#include "symbol/dwarf_catalog.h"
#include "symbol/elf_catalog.h"
#include "symbol/window.h"
#include "symbol/merged.h"

typedef struct tb_symbol_discovery TbSymbolDiscovery_t;
typedef struct tb_symbol_discovery_work TbSymbolDiscoveryWork_t;

typedef struct {
    uint64_t                              handle;
    TbSymbolArtifactCapture_t             capture;
    TbSymbolStorageKey_t                  root_key;
    const char                           *root;
    TbSymbolCompanionOrigin_e             origin;
    unsigned                              provenance;
    TbSymbolMatchText_t                   origin_path;
    TbSymbolMatchText_t                   image_directory;
    size_t                                entry_limit;
    size_t                                index_bytes;
    size_t                                temporary_bytes;
    TbSymbolDwarfSourceLimits_t           sources;
    TbSymbolDwarfSemanticLimits_t         semantics;
    size_t                                text_bytes;
    size_t                                line_entries;
    size_t                                line_fields;
    size_t                                line_rows;
    size_t                                line_files;
    size_t                                path_bytes;
    uint64_t                              string_section;
    uint64_t                              line_string_section;
    uint64_t                              offset_section;
    uint64_t                              line_section;
    const TbSymbolDwarfSourceSelection_t *selections;
    size_t                                selection_count;
    const TbSymbolDwarfInfoAssociation_t *associations;
    size_t                                association_count;
} TbSymbolDiscoveryBuild_t;

typedef struct {
    uint64_t                 handle;
    uint64_t                 process_generation;
    TbSymbolWorkIdentity_t   query;
    uint64_t                 begin;
    unsigned                 kinds;
    unsigned                 roles;
    unsigned                 provenance;
    unsigned                 origins;
    TbSymbolPatternRequest_t name;
    TbSymbolPatternRequest_t path;
    bool                     filter_path;
} TbSymbolDiscoveryWindow_t;

enum {
    TB_SYMBOL_DISCOVERY_BUILD_BYTES = 304,
    TB_SYMBOL_DISCOVERY_WINDOW_BYTES = 112,
    TB_SYMBOL_DISCOVERY_RECEIPT_BYTES = 400,
    TB_SYMBOL_DISCOVERY_WINDOW_IDENTITY = 24,
    TB_SYMBOL_DISCOVERY_MIN_BYTES = 2048
};

/* Private version-1 explicit big-endian schemas, no C ABI/pointers. Caller owns
 * output capacity without overlap with any input. A zero size signals invalid
 * shape/overflow. Build strings:
 * protected root including NUL, raw origin, raw optional image directory.
 * Explicit source selections/INFO associations only: Search never discovers
 * paths, admits companions, invokes GDB or reopens an origin. */
size_t tb_symbol_discovery_build_size(TbSymbolDiscoveryBuild_t request);
bool tb_symbol_discovery_build_encode(TbSymbolDiscoveryBuild_t request, void *output, size_t bytes);
/* DETAILS: five u64 physical-record coordinates followed by an exact BUILD
 * recipe. Reconstructs that record over frozen backing without adopting an index
 * or changing handle lookup. record_details defines the complete result packet. */
size_t tb_symbol_discovery_window_size(TbSymbolDiscoveryWindow_t request);
bool tb_symbol_discovery_window_encode(TbSymbolDiscoveryWindow_t request, void *output, size_t bytes);

/* Combined QUERY wraps a complete window request in two u64 lengths followed
 * by the exact ordered handle inventory. query.handle is an unused nonzero
 * envelope field. Empty captured scopes are supported. No implicit file work. */
size_t tb_symbol_discovery_combined_size(TbSymbolDiscoveryWindow_t query, size_t count);
bool tb_symbol_discovery_combined_encode(TbSymbolDiscoveryWindow_t query, const uint64_t *handles,
    size_t count, void *output, size_t bytes);

/* Coverage fields retain their producer's meaning; neither full artifact
 * completeness nor independent frontend evidence follows from this receipt.
 * Importer checks exact request/process release and every required scope. */
typedef struct {
    uint64_t                       handle;
    uint64_t                       process_generation;
    TbSymbolArtifactCapture_t      capture;
    TbSymbolCompanionOrigin_e      origin;
    unsigned                       provenance;
    uint64_t                       records;
    TbSymbolElfCatalogCoverage_t   elf;
    TbSymbolDwarfCatalogCoverage_t dwarf;
} TbSymbolDiscoveryReceipt_t;

bool tb_symbol_discovery_receipt_decode(const void *input, size_t bytes, TbSymbolDiscoveryReceipt_t *receipt);

/* Worker-local disposable cache; positive explicit entry capacity and shared
 * decoder budget; policy supplies bounded startup defaults. Handles increase within
 * one helper process and never retarget after drop. Cache entries own indexes
 * independently of BUILD jobs; QUERY jobs pin entries until retirement. Each
 * QUERY reconstructs its complete match plan and selected window under the heavy
 * operation deadline. Its committed query identity is separate from the outer
 * asynchronous request identity. DROP removes future lookup eligibility without
 * invalidating a pinned query or independently retained validation evidence. */
typedef struct {
    size_t   entries;
    uint64_t process_generation;
} TbSymbolDiscoveryConfig_t;

TbSymbolDiscovery_t *tb_symbol_discovery_create(TbSymbolBudget_t *decoder, TbSymbolDiscoveryConfig_t config);
/* Call only after every work owner has retired. Releases one cache entry per
 * call; false preserves remaining accounting. No source/path reopening. */
bool tb_symbol_discovery_discard(TbSymbolDiscovery_t *owner);

/* Owned-allocation telemetry, not metadata evidence or RSS. Decoder usage also
 * includes pending/detached owners; lookup indexes count adopted entries only.
 * Constant-time snapshot in the helper's single event loop. */
typedef struct {
    uint64_t generation;
    size_t   decoder_limit;
    size_t   decoder_used;
    size_t   decoder_peak;
    size_t   entries;
    size_t   lookup_entries;
    size_t   lookup_index_bytes;
} TbSymbolDiscoveryUsage_t;

bool tb_symbol_discovery_usage(const TbSymbolDiscovery_t *owner, uint64_t generation,
    TbSymbolDiscoveryUsage_t *usage);
TbSymbolDiscoveryWork_t *tb_symbol_discovery_work_create(TbSymbolDiscovery_t *owner,
    uint32_t operation, const void *arguments, size_t bytes);
TbSymbolWorkResult_t tb_symbol_discovery_work_step(TbSymbolDiscoveryWork_t *work, size_t max_bytes);
typedef struct {
    unsigned                     stage;
    TbSymbolDwarfCatalogStatus_e catalog;
    TbSymbolFileFailure_e        read;
    uint64_t                     record;
    int                          system_error;
} TbSymbolDiscoveryFailure_t;

TbSymbolDiscoveryFailure_t tb_symbol_discovery_work_failure(const TbSymbolDiscoveryWork_t *work);
/* Complete success only. Payload borrows work through bounded discard. */
bool tb_symbol_discovery_work_result(const TbSymbolDiscoveryWork_t *work,
    const unsigned char **payload, size_t *bytes);
/* Revokes candidate access and retires at most one child/ownership group per
 * call. False retains state/accounting. Release proof must wait for true. */
bool tb_symbol_discovery_work_discard(TbSymbolDiscoveryWork_t *work);

#endif // THE_BUGGER_SYMBOL_DISCOVERY_H
