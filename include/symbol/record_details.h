#ifndef THE_BUGGER_SYMBOL_RECORD_DETAILS_H
#define THE_BUGGER_SYMBOL_RECORD_DETAILS_H

#include "symbol/discovery.h"
#include "symbol/dwarf_callable.h"
#include "symbol/inline_details.h"

enum {
    TB_SYMBOL_DETAIL_HEADER            = 224,
    TB_SYMBOL_DETAIL_SOURCE_BYTES      = 104,
    TB_SYMBOL_DETAIL_RELATION_BYTES    = 88,
    TB_SYMBOL_DETAIL_INLINE_BYTES      = 176,
    TB_SYMBOL_DETAIL_FIELDS            = 4,
    TB_SYMBOL_DETAIL_SIGNATURE         = 3,
    TB_SYMBOL_DETAIL_NAME_PRESENT      = 1,
    TB_SYMBOL_DETAIL_QUALIFIED_PRESENT = 2,
    TB_SYMBOL_DETAIL_LINKAGE_PRESENT   = 4,
    TB_SYMBOL_DETAIL_SIGNATURE_PRESENT = 8,
    TB_SYMBOL_DETAIL_INLINE_EXAMINED   = 16
};

typedef struct {
    TbSymbolRecordId_t              owner;
    TbSymbolMatchText_t             path;
    uint64_t                        line;
    uint64_t                        column;
    uint64_t                        derivation;
    TbSymbolDwarfProvenanceStatus_e status;
    bool                            has_line;
    bool                            has_column;
    bool                            ambiguous;
    bool                            partial;
    bool                            md5_available;
    unsigned char                   md5[16];
} TbSymbolDetailSource_t;

typedef struct {
    TbSymbolRecordId_t     source;
    TbSymbolRecordId_t     target;
    TbSymbolRelationKind_e kind;
} TbSymbolDetailRelation_t;

typedef struct {
    TbSymbolRecordId_t       record;
    TbSymbolRecordId_t       parent;
    TbSymbolRecordId_t       origin;
    TbSymbolConstantStatus_e status[3];
    uint64_t                 coordinates[3];
    bool                     origin_available;
} TbSymbolDetailInline_t;

typedef struct {
    TbSymbolArtifactCapture_t capture;
    TbSymbolRecordId_t        record;
    uint64_t                  section_bytes;
    TbSymbolEntityKind_e      kind;
    TbSymbolEntityRole_e      role;
    unsigned                  flags;
    uint64_t                  name_status;
    uint64_t                  signature_status;
    uint64_t                  source_status;
    size_t                    sources;
    size_t                    relationships;
    size_t                    inline_instances;
    TbSymbolMatchText_t       fields[TB_SYMBOL_DETAIL_FIELDS];
} TbSymbolDetailView_t;

typedef struct tb_symbol_record_details TbSymbolRecordDetails_t;

/* Exact selected record over the same explicit ready inventory used by discovery.
 * Borrow recipe, directory, sources and frozen descriptor through bounded discard.
 * Native metadata only: no acquisition, source file access, runtime resolution,
 * evaluation or debugger call. Full binary-safe names/signatures and each source
 * derivation retain their physical owners. Packet storage also stays within the
 * existing 1 MiB wire envelope, with typed resource failure rather than truncation. */
TbSymbolRecordDetails_t *tb_symbol_record_details_create(TbSymbolDiscoveryBuild_t      recipe,
                                                         TbSymbolSectionsView_t        directory,
                                                         const TbSymbolDwarfSources_t *sources,
                                                         TbSymbolRecordId_t selected, int descriptor,
                                                         TbSymbolBudget_t *account);
TbSymbolOutcome_e tb_symbol_record_details_step(TbSymbolRecordDetails_t *details, size_t max_bytes);
bool tb_symbol_record_details_payload(const TbSymbolRecordDetails_t *details, TbSymbolMatchText_t *payload);
uint64_t tb_symbol_record_details_progress(const TbSymbolRecordDetails_t *details);
TbSymbolFileFailure_t tb_symbol_record_details_failure(const TbSymbolRecordDetails_t *details);
bool tb_symbol_record_details_discard(TbSymbolRecordDetails_t *details);

/* Private version-1 packet. Header and individual complete items borrow immutable
 * payload through use; shape validation grants no independent metadata authority.
 * The frontend importer walks every item before publication, verifies the exact
 * captured record/context and matching worker retirement, and owns the bytes.
 * Header returns the first source offset; source advances it, then relationships
 * follow. All getters preserve outputs on invalid framing or physical shapes. */
bool tb_symbol_detail_header(TbSymbolMatchText_t payload, TbSymbolDetailView_t *view, size_t *offset);
bool tb_symbol_detail_source(TbSymbolMatchText_t payload, size_t *offset, TbSymbolDetailSource_t *source);
bool tb_symbol_detail_relation(TbSymbolMatchText_t payload, size_t *offset,
                               TbSymbolDetailRelation_t *relation);
/* Exact references to the selected physical record in its own compilation unit,
 * not a whole-artifact or semantic-equivalence inventory. Includes nesting and
 * direct call coordinates; missing and unsupported values remain distinct. */
bool tb_symbol_detail_inline(TbSymbolMatchText_t payload, size_t *offset, TbSymbolDetailInline_t *instance);

#endif // THE_BUGGER_SYMBOL_RECORD_DETAILS_H
