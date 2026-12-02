#ifndef THE_BUGGER_SYMBOL_SCALAR_TYPE_H
#define THE_BUGGER_SYMBOL_SCALAR_TYPE_H

#include "symbol/discovery.h"
#include "symbol/scalar.h"

enum { TB_SYMBOL_SCALAR_TYPES = 32 };

typedef struct {
    TbSymbolScalarSchema_t schema;
    TbSymbolRecordId_t     records[TB_SYMBOL_SCALAR_TYPES];
    uint64_t              section_bytes[TB_SYMBOL_SCALAR_TYPES];
    size_t                count;
} TbSymbolScalarDescription_t;

typedef struct tb_symbol_scalar_type TbSymbolScalarType_t;

/* Borrow the exact complete variable semantic context and ready sources. No
 * runtime or ABI guess: supported direct size/encoding plus validated TYPE
 * relationships only. Named enum values retain full bounded names; over-limit
 * names/counts and unsupported representations yield Unsupported, never prefixes.
 * The job's existing deadline/cancellation and construction budget apply. */
TbSymbolScalarType_t *tb_symbol_scalar_type_create(TbSymbolDiscoveryBuild_t recipe,
    TbSymbolSectionsView_t directory, const TbSymbolDwarfSources_t *sources,
    const TbSymbolDwarfSemantics_t *semantics, int descriptor, TbSymbolBudget_t *account);
TbSymbolOutcome_e tb_symbol_scalar_type_step(TbSymbolScalarType_t *type, size_t max_bytes);
bool tb_symbol_scalar_type_view(const TbSymbolScalarType_t *type, TbSymbolScalarDescription_t *view);
uint64_t tb_symbol_scalar_type_progress(const TbSymbolScalarType_t *type);
bool tb_symbol_scalar_type_discard(TbSymbolScalarType_t *type);

#endif // THE_BUGGER_SYMBOL_SCALAR_TYPE_H
