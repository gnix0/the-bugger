#ifndef THE_BUGGER_SYMBOL_RECORD_PREPARE_H
#define THE_BUGGER_SYMBOL_RECORD_PREPARE_H

#include "symbol/discovery.h"
#include "symbol/location.h"
#include "symbol/prepared.h"
#include "symbol/scalar_type.h"

typedef struct tb_symbol_record_prepare TbSymbolRecordPrepare_t;

enum {
    TB_SYMBOL_PREPARATION_BYTES = 192,
    TB_SYMBOL_SCALAR_PREPARATION_BYTES = TB_SYMBOL_PREPARATION_BYTES + 56 +
        TB_SYMBOL_SCALAR_TYPES * 48 + TB_SYMBOL_SCALAR_ENUMS * (8 + TB_SYMBOL_SCALAR_NAME)
};

typedef struct {
    TbSymbolArtifactCapture_t  capture;
    TbSymbolPreparedLocation_t location;
    uint64_t                   metadata_bytes;
    uint64_t                   address_section;
    uint64_t                   address_offset;
    uint64_t                   address_section_bytes;
    unsigned                   address_bytes;
    bool                       indexed;
} TbSymbolRecordPreparation_t;

/* Helper-only exact record preparation over the captured ready inventory. No
 * index adoption, origin reopening, runtime mapping, expression evaluation or MI.
 * Reuses complete semantic contexts and CU-specific indexed-address validation.
 * Only supported standalone code entries and ordinary data storage; unsupported
 * locations never produce a guessed address. Source preparation uses the existing
 * exact Source metadata producer, independently of this location producer. */
TbSymbolRecordPrepare_t *tb_symbol_record_prepare_create(TbSymbolDiscoveryBuild_t      recipe,
                                                         TbSymbolSectionsView_t        directory,
                                                         const TbSymbolDwarfSources_t *sources,
                                                         TbSymbolRecordId_t selected, bool scalar,
                                                         int descriptor,
                                                         TbSymbolBudget_t *account);
TbSymbolOutcome_e tb_symbol_record_prepare_step(TbSymbolRecordPrepare_t *prepare, size_t max_bytes);
uint64_t tb_symbol_record_prepare_progress(const TbSymbolRecordPrepare_t *prepare);
TbSymbolFileFailure_t tb_symbol_record_prepare_failure(const TbSymbolRecordPrepare_t *prepare);
bool tb_symbol_record_prepare_payload(const TbSymbolRecordPrepare_t *prepare, TbSymbolMatchText_t *payload);
bool tb_symbol_record_prepare_discard(TbSymbolRecordPrepare_t *prepare);
/* Strict private wire shape only. Importers additionally establish exact work,
 * captured content/context and retirement evidence before publishing facts. */
bool tb_symbol_record_preparation_encode(TbSymbolRecordPreparation_t view, void *output, size_t bytes);
bool tb_symbol_record_preparation_decode(TbSymbolMatchText_t payload, TbSymbolRecordPreparation_t *view);

bool tb_symbol_scalar_preparation_encode(TbSymbolRecordPreparation_t location,
    const TbSymbolScalarDescription_t *scalar, void *output, size_t bytes);
bool tb_symbol_scalar_preparation_decode(TbSymbolMatchText_t payload,
    TbSymbolRecordPreparation_t *location, TbSymbolScalarDescription_t *scalar);

#endif // THE_BUGGER_SYMBOL_RECORD_PREPARE_H
