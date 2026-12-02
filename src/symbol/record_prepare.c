#include "symbol/record_prepare.h"
#include "symbol/protocol.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    PREPARE_SEMANTICS,
    PREPARE_SYMBOLS,
    PREPARE_SYMBOL,
    PREPARE_ATTRIBUTE,
    PREPARE_EXPRESSION,
    PREPARE_ROOT,
    PREPARE_ADDRESS_NAME,
    PREPARE_ADDRESS_READ_NAME,
    PREPARE_TABLES,
    PREPARE_BIND,
    PREPARE_VALUE,
    PREPARE_STORAGE,
    PREPARE_RELOCATIONS,
    PREPARE_SCALAR,
    PREPARE_DONE
} PreparePhase_e;

struct tb_symbol_record_prepare {
    TbSymbolBudget_t            *account;
    TbSymbolDiscoveryBuild_t     recipe;
    TbSymbolSectionsView_t       directory;
    TbSymbolDwarfSemantics_t    *semantics;
    TbSymbolDwarfSemanticView_t  semantic;
    TbSymbolSymbols_t           *symbols;
    TbSymbolFile_t              *reader;
    TbSymbolTables_t            *tables;
    TbSymbolTableValue_t        *value;
    TbSymbolTableBinding_t       binding;
    TbSymbolCode_t               code;
    TbSymbolAttributes_t         lookup;
    TbSymbolCodeView_t           root;
    TbSymbolLocationExpression_t expression;
    TbSymbolRecordPreparation_t  view;
    TbSymbolScalarType_t        *scalar;
    const TbSymbolDwarfSources_t *sources;
    bool                         want_scalar;
    size_t                       payload_bytes;
    uint64_t                     cursor;
    uint64_t                     selected_storage;
    uint64_t                     progress;
    unsigned char                payload[TB_SYMBOL_SCALAR_PREPARATION_BYTES];
    int                          descriptor;
    PreparePhase_e               phase;
    TbSymbolOutcome_e            outcome;
};

static TbSymbolOutcome_e location_outcome(TbSymbolLocationStatus_e status)
{
    switch (status) {
    case TB_SYMBOL_LOCATION_COMPLETE:
        return TB_SYMBOL_SUCCESS;
    case TB_SYMBOL_LOCATION_ABSENT:
    case TB_SYMBOL_LOCATION_DEPENDENCY:
    case TB_SYMBOL_LOCATION_UNSUPPORTED:
        return TB_SYMBOL_UNSUPPORTED;
    case TB_SYMBOL_LOCATION_MALFORMED:
    case TB_SYMBOL_LOCATION_INVALID:
        return TB_SYMBOL_MALFORMED;
    }

    return TB_SYMBOL_MALFORMED;
}


TbSymbolRecordPrepare_t *tb_symbol_record_prepare_create(TbSymbolDiscoveryBuild_t      recipe,
                                                         TbSymbolSectionsView_t        directory,
                                                         const TbSymbolDwarfSources_t *sources,
                                                         TbSymbolRecordId_t selected, bool scalar,
                                                         int descriptor,
                                                         TbSymbolBudget_t *account)
{
    if (!account || !directory.header || !directory.entries || !tb_symbol_record_valid(&selected) ||
        selected.content_id != recipe.capture.content || selected.section_index >= directory.count ||
        descriptor < 0 || (selected.kind == TB_SYMBOL_RECORD_DIE && !sources) ||
        !tb_symbol_budget_reserve(account, sizeof(TbSymbolRecordPrepare_t)))
        return NULL;

    TbSymbolRecordPrepare_t *prepare = calloc(1, sizeof(*prepare));
    if (!prepare) {
        (void)tb_symbol_budget_release(account, sizeof(*prepare));
        return NULL;
    }
    prepare->want_scalar          = scalar;
    prepare->sources              = sources;
    prepare->account              = account;
    prepare->recipe               = recipe;
    prepare->directory            = directory;
    prepare->descriptor           = descriptor;
    prepare->view.capture         = recipe.capture;
    prepare->view.location.record = selected;
    prepare->view.metadata_bytes  = directory.entries[selected.section_index].header.bytes;
    prepare->view.address_section = UINT64_MAX;
    prepare->selected_storage     = UINT64_MAX;
    prepare->reader               = tb_symbol_file_create(recipe.capture.backing, descriptor, account);
    if (!prepare->reader) {
        (void)tb_symbol_record_prepare_discard(prepare);
        return NULL;
    }
    if (directory.header->object_type != ET_EXEC && directory.header->object_type != ET_DYN) {
        prepare->outcome = TB_SYMBOL_UNSUPPORTED;
        return prepare;
    }
    if (selected.kind == TB_SYMBOL_RECORD_DIE) {
        prepare->semantics = tb_symbol_dwarf_semantics_create(
            (TbSymbolDwarfSemanticsRequest_t) {
                .sources           = sources,
                .selected          = {
                    .backing       = recipe.capture.backing,
                    .section_index = selected.section_index,
                    .unit_offset   = selected.unit_offset,
                    .record_offset = selected.record_offset,
                    .entry_index   = UINT64_MAX
                },
                .associations      = recipe.associations,
                .association_count = recipe.association_count,
                .limits            = recipe.semantics
            },
            account);
        if (!prepare->semantics)
            prepare->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    } else {
        prepare->symbols = tb_symbol_symbols_create(
            directory,
            (TbSymbolTableSelection_t) {
                .section_index = selected.section_index,
                .descriptor    = descriptor
            },
            account);
        prepare->phase = PREPARE_SYMBOLS;
        if (!prepare->symbols)
            prepare->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    }

    return prepare;
}


static void semantics_step(TbSymbolRecordPrepare_t *prepare)
{
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(prepare->semantics, 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status != TB_SYMBOL_SEMANTIC_READY ||
        !tb_symbol_dwarf_semantics_view(prepare->semantics, &prepare->semantic)) {
        prepare->outcome =
            status == TB_SYMBOL_SEMANTIC_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_SEMANTIC_DEPENDENCY || status == TB_SYMBOL_SEMANTIC_UNSUPPORTED
                ? TB_SYMBOL_UNSUPPORTED
                : TB_SYMBOL_MALFORMED;
        return;
    }

    TbSymbolDwarfSemanticView_t semantic = prepare->semantic;
    if (semantic.role != TB_SYMBOL_ROLE_DEFINITION ||
        (semantic.entity.kind != TB_SYMBOL_ENTITY_DATA &&
         semantic.entity.kind != TB_SYMBOL_ENTITY_FUNCTION) ||
        (semantic.entity.kind == TB_SYMBOL_ENTITY_DATA &&
         semantic.locality.value != TB_SYMBOL_SCOPE_NONLOCAL)) {
        prepare->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    prepare->view.location.kind =
        semantic.entity.kind == TB_SYMBOL_ENTITY_DATA ? TB_SYMBOL_PREPARE_DATA : TB_SYMBOL_PREPARE_CODE;
    if (semantic.entity.kind == TB_SYMBOL_ENTITY_FUNCTION) {
        if (tb_symbol_code_init(&prepare->code, semantic.source.units, semantic.source.tree,
                                (TbSymbolCodeSelection_t) {
                                    .unit_index = semantic.source.unit_index,
                                    .die_index  = semantic.selected.entry_index
                                }) ==
            TB_SYMBOL_CODE_INVALID) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        prepare->phase = PREPARE_ROOT;
    } else {
        if (tb_symbol_attributes_init(
                &prepare->lookup, semantic.source.tree,
                (TbSymbolAttributeSelection_t) {
                    .die_index = semantic.selected.entry_index,
                    .name      = 0x02
                }) ==
            TB_SYMBOL_ATTRIBUTE_INVALID) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        prepare->phase = PREPARE_ATTRIBUTE;
    }
}


static void attribute_step(TbSymbolRecordPrepare_t *prepare)
{
    TbSymbolAttributeStatus_e status = tb_symbol_attributes_step(&prepare->lookup, 256);
    if (status == TB_SYMBOL_ATTRIBUTE_PENDING)
        return;
    if (status != TB_SYMBOL_ATTRIBUTE_UNIQUE) {
        prepare->outcome =
            status == TB_SYMBOL_ATTRIBUTE_MISSING ? TB_SYMBOL_UNSUPPORTED : TB_SYMBOL_MALFORMED;
        return;
    }

    uint64_t index;
    if (!tb_symbol_attributes_unique(&prepare->lookup, &index) ||
        index >= prepare->semantic.source.tree.attribute_count) {
        prepare->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    TbSymbolDieAttribute_t attribute = prepare->semantic.source.tree.attributes[index];
    uint64_t               form      = attribute.value.form;
    if (form != TB_SYMBOL_FORM_EXPRLOC && form != TB_SYMBOL_FORM_BLOCK && form != TB_SYMBOL_FORM_BLOCK1 &&
        form != TB_SYMBOL_FORM_BLOCK2 && form != TB_SYMBOL_FORM_BLOCK4) {
        prepare->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    if (!attribute.value.payload_bytes || attribute.value.payload_bytes > 11) {
        prepare->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }

    TbSymbolElfSection_t section =
        prepare->directory.entries[prepare->view.location.record.section_index].header;
    uint64_t offset;
    if (!tb_symbol_range(attribute.value.payload_offset, attribute.value.payload_bytes, section.bytes) ||
        !tb_symbol_add(section.offset, attribute.value.payload_offset, &offset) ||
        !tb_symbol_file_request(
            prepare->reader,
            (TbSymbolFileRange_t) {
                .offset = offset,
                .bytes  = (size_t)attribute.value.payload_bytes
            })) {
        prepare->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    prepare->phase = PREPARE_EXPRESSION;
}


static void address_ready(TbSymbolRecordPrepare_t *prepare, uint64_t address)
{
    prepare->view.location.address = address;
    prepare->cursor                = 0;
    prepare->phase                 = PREPARE_STORAGE;
}


static void expression_step(TbSymbolRecordPrepare_t *prepare, size_t max_bytes)
{
    TbSymbolOutcome_e outcome = tb_symbol_file_step(prepare->reader, max_bytes);
    if (outcome != TB_SYMBOL_SUCCESS) {
        prepare->outcome = outcome;
        return;
    }

    TbSymbolFileView_t        bytes;
    TbSymbolDwarfSourceView_t source = prepare->semantic.source;
    if (!tb_symbol_file_view(prepare->reader, &bytes) || source.unit_index >= source.units.count) {
        prepare->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    prepare->outcome = location_outcome(tb_symbol_location_expression(
        bytes.data, bytes.bytes,
        (TbSymbolLocationEncoding_t) {
            .address_bytes = source.units.entries[source.unit_index].header.address_bytes,
            .byte_order    = prepare->directory.header->byte_order
        },
        &prepare->expression));
    if (prepare->outcome != TB_SYMBOL_SUCCESS)
        return;

    prepare->outcome = TB_SYMBOL_PENDING;
    if (prepare->expression.kind == TB_SYMBOL_LOCATION_ADDRESS) {
        address_ready(prepare, prepare->expression.value);
        return;
    }
    if (tb_symbol_code_init(&prepare->code, source.units, source.tree,
                            (TbSymbolCodeSelection_t) {
                                .unit_index = source.unit_index,
                                .die_index  = 0
                            }) ==
        TB_SYMBOL_CODE_INVALID) {
        prepare->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    prepare->phase = PREPARE_ROOT;
}


static void code_step(TbSymbolRecordPrepare_t *prepare)
{
    TbSymbolCodeStatus_e status = tb_symbol_code_step(&prepare->code, 256);
    if (status == TB_SYMBOL_CODE_PENDING)
        return;
    if (status == TB_SYMBOL_CODE_SCHEMA) {
        TbSymbolAbbrevView_t schema;
        if (!tb_symbol_abbrev_view(prepare->semantic.source.abbrev, &schema)) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        (void)tb_symbol_code_schema(&prepare->code, &schema);
        return;
    }
    if (status != TB_SYMBOL_CODE_COMPLETE || !tb_symbol_code_view(&prepare->code, &prepare->root)) {
        prepare->outcome = status == TB_SYMBOL_CODE_UNSUPPORTED || status == TB_SYMBOL_CODE_DEPENDENCY
                               ? TB_SYMBOL_UNSUPPORTED
                               : TB_SYMBOL_MALFORMED;
        return;
    }

    if (prepare->view.location.kind == TB_SYMBOL_PREPARE_CODE && prepare->root.die_index) {
        TbSymbolCodeFact_t low = prepare->root.fields[TB_SYMBOL_CODE_LOW];
        if (low.kind != TB_SYMBOL_CODE_ADDRESS && low.kind != TB_SYMBOL_CODE_ADDRESS_INDEX) {
            prepare->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        prepare->expression = (TbSymbolLocationExpression_t) {
            .encoding = {
                .address_bytes = prepare->root.unit.address_bytes,
                .byte_order    = prepare->directory.header->byte_order
            },
            .kind     = low.kind == TB_SYMBOL_CODE_ADDRESS ? TB_SYMBOL_LOCATION_ADDRESS
                                                           : TB_SYMBOL_LOCATION_ADDRESS_INDEX,
            .value    = low.value
        };
        if (prepare->expression.kind == TB_SYMBOL_LOCATION_ADDRESS) {
            address_ready(prepare, low.value);
            return;
        }
        TbSymbolDwarfSourceView_t source = prepare->semantic.source;
        if (tb_symbol_code_init(&prepare->code, source.units, source.tree,
                                (TbSymbolCodeSelection_t) {
                                    .unit_index = source.unit_index,
                                    .die_index  = 0
                                }) ==
            TB_SYMBOL_CODE_INVALID) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
        }
        return;
    }

    prepare->cursor = 0;
    prepare->phase  = PREPARE_ADDRESS_NAME;
}


static void address_name_step(TbSymbolRecordPrepare_t *prepare)
{
    if (prepare->cursor == prepare->directory.count) {
        if (prepare->view.address_section == UINT64_MAX) {
            prepare->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        prepare->tables = tb_symbol_tables_create(
            prepare->directory,
            (TbSymbolTablesSelection_t) {
                .section_index = prepare->view.address_section,
                .kind          = TB_SYMBOL_TABLE_ADDRESSES,
                .descriptor    = prepare->descriptor
            },
            prepare->account);
        if (!prepare->tables)
            prepare->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        else
            prepare->phase = PREPARE_TABLES;
        return;
    }

    TbSymbolSectionEntry_t section = prepare->directory.entries[prepare->cursor++];
    if (!section.has_name || section.name_bytes != sizeof(".debug_addr") - 1)
        return;
    if (!tb_symbol_file_request(prepare->reader, (TbSymbolFileRange_t) {
        .offset = section.name_offset,
        .bytes  = sizeof(".debug_addr")
    })) {
        prepare->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    prepare->phase = PREPARE_ADDRESS_READ_NAME;
}


static void storage_step(TbSymbolRecordPrepare_t *prepare)
{
    if (prepare->cursor == prepare->directory.count) {
        if (prepare->selected_storage == UINT64_MAX) {
            prepare->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        prepare->view.location.section = prepare->selected_storage;
        prepare->cursor                = 0;
        prepare->phase                 = PREPARE_RELOCATIONS;
        return;
    }

    uint64_t             index   = prepare->cursor++;
    TbSymbolElfSection_t section = prepare->directory.entries[index].header;
    uint64_t             address = prepare->view.location.address;
    if (!(section.flags & (uint64_t)SHF_ALLOC) || address < section.address ||
        !tb_symbol_range(address - section.address,
                         prepare->view.location.bytes ? prepare->view.location.bytes : 1, section.bytes))
        return;
    if ((section.flags & (uint64_t)(SHF_TLS | SHF_COMPRESSED)) ||
        (section.type != SHT_PROGBITS && section.type != SHT_NOBITS) ||
        (prepare->view.location.kind == TB_SYMBOL_PREPARE_CODE &&
         (!(section.flags & (uint64_t)SHF_EXECINSTR) || section.type == SHT_NOBITS)) ||
        (prepare->selected_storage != UINT64_MAX && prepare->selected_storage != index)) {
        prepare->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    prepare->selected_storage = index;
}


static void encode(TbSymbolRecordPrepare_t *prepare)
{
    if (!tb_symbol_record_preparation_encode(prepare->view, prepare->payload, TB_SYMBOL_PREPARATION_BYTES)) {
        prepare->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    prepare->payload_bytes = TB_SYMBOL_PREPARATION_BYTES;
    prepare->phase   = PREPARE_DONE;
    prepare->outcome = TB_SYMBOL_SUCCESS;
}


static uint64_t child_progress(const TbSymbolRecordPrepare_t *prepare)
{
    uint64_t progress =
        tb_symbol_dwarf_semantics_progress(prepare->semantics) +
        tb_symbol_symbols_progress(prepare->symbols) + tb_symbol_file_progress(prepare->reader) +
        tb_symbol_tables_progress(prepare->tables) + tb_symbol_table_value_progress(prepare->value) +
        tb_symbol_scalar_type_progress(prepare->scalar) +
        prepare->code.field + prepare->code.schema_cursor + prepare->binding.cursor + prepare->lookup.cursor;
    for (unsigned i = 0; i < TB_SYMBOL_CODE_FIELDS; ++i)
        progress += prepare->code.lookup[i].cursor;

    return progress;
}


TbSymbolOutcome_e tb_symbol_record_prepare_step(TbSymbolRecordPrepare_t *prepare, size_t max_bytes)
{
    if (!prepare || max_bytes < 64 || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_MALFORMED;
    if (prepare->outcome != TB_SYMBOL_PENDING)
        return prepare->outcome;

    uint64_t       before = child_progress(prepare);
    PreparePhase_e phase  = prepare->phase;
    switch (phase) {
    case PREPARE_SEMANTICS:
        semantics_step(prepare);
        break;
    case PREPARE_SYMBOLS:
        prepare->outcome = tb_symbol_symbols_step(prepare->symbols, max_bytes);
        if (prepare->outcome == TB_SYMBOL_SUCCESS) {
            prepare->outcome = TB_SYMBOL_PENDING;
            prepare->phase   = PREPARE_SYMBOL;
        }
        break;
    case PREPARE_SYMBOL: {
        TbSymbolSymbolsView_t symbols;
        if (!tb_symbol_symbols_view(prepare->symbols, &symbols) ||
            symbols.kind != prepare->view.location.record.kind) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        if (prepare->cursor == symbols.count) {
            prepare->outcome = TB_SYMBOL_STALE;
            break;
        }
        TbSymbolElfEntry_t entry = symbols.entries[prepare->cursor++];
        if (entry.record_offset != prepare->view.location.record.record_offset)
            break;
        if (entry.section_index >= prepare->directory.count) {
            prepare->outcome = TB_SYMBOL_UNSUPPORTED;
            break;
        }
        TbSymbolElfLocation_t location;
        prepare->outcome = location_outcome(tb_symbol_location_elf(
            (TbSymbolElfLocationRequest_t) {
                .record          = prepare->view.location.record,
                .entry           = entry,
                .section         = prepare->directory.entries[entry.section_index].header,
                .table_section   = symbols.table_section,
                .storage_section = entry.section_index,
                .object_type     = prepare->directory.header->object_type,
                .address_bytes   = prepare->directory.header->address_bytes
            },
            &location));
        if (prepare->outcome == TB_SYMBOL_SUCCESS) {
            prepare->view.location.kind  = location.code ? TB_SYMBOL_PREPARE_CODE : TB_SYMBOL_PREPARE_DATA;
            prepare->view.location.bytes = location.bytes;
            prepare->outcome             = TB_SYMBOL_PENDING;
            address_ready(prepare, location.address);
        }
        break;
    }
    case PREPARE_ATTRIBUTE:
        attribute_step(prepare);
        break;
    case PREPARE_EXPRESSION:
        expression_step(prepare, max_bytes);
        break;
    case PREPARE_ROOT:
        code_step(prepare);
        break;
    case PREPARE_ADDRESS_NAME:
        address_name_step(prepare);
        break;
    case PREPARE_ADDRESS_READ_NAME: {
        prepare->outcome = tb_symbol_file_step(prepare->reader, max_bytes);
        if (prepare->outcome != TB_SYMBOL_SUCCESS)
            break;
        TbSymbolFileView_t name;
        if (!tb_symbol_file_view(prepare->reader, &name)) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        if (memcmp(name.data, ".debug_addr", sizeof(".debug_addr")) == 0) {
            if (prepare->view.address_section != UINT64_MAX) {
                prepare->outcome = TB_SYMBOL_MALFORMED;
                break;
            }
            prepare->view.address_section = prepare->cursor - 1;
        }
        prepare->outcome = TB_SYMBOL_PENDING;
        prepare->phase   = PREPARE_ADDRESS_NAME;
        break;
    }
    case PREPARE_TABLES: {
        prepare->outcome = tb_symbol_tables_step(prepare->tables, max_bytes);
        if (prepare->outcome != TB_SYMBOL_SUCCESS)
            break;
        TbSymbolTablesView_t tables;
        if (!tb_symbol_tables_view(prepare->tables, &tables) ||
            tb_symbol_table_binding_init(&prepare->binding, tables, prepare->root) ==
                TB_SYMBOL_TABLE_BIND_INVALID) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        prepare->outcome = TB_SYMBOL_PENDING;
        prepare->phase   = PREPARE_BIND;
        break;
    }
    case PREPARE_BIND: {
        TbSymbolTableBindStatus_e status = tb_symbol_table_binding_step(&prepare->binding, 256);
        if (status == TB_SYMBOL_TABLE_BIND_PENDING)
            break;
        TbSymbolTableBindingView_t binding;
        if (status != TB_SYMBOL_TABLE_BIND_FOUND ||
            !tb_symbol_table_binding_view(&prepare->binding, &binding)) {
            prepare->outcome =
                status == TB_SYMBOL_TABLE_BIND_DEPENDENCY || status == TB_SYMBOL_TABLE_BIND_UNSUPPORTED
                    ? TB_SYMBOL_UNSUPPORTED
                    : TB_SYMBOL_MALFORMED;
            break;
        }
        if (prepare->expression.value >= binding.table.count) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        prepare->value =
            tb_symbol_table_value_create(prepare->directory, binding,
                                         (TbSymbolTableValueSelection_t) {
                                             .index      = prepare->expression.value,
                                             .descriptor = prepare->descriptor
                                         },
                                         prepare->account);
        if (!prepare->value)
            prepare->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        else
            prepare->phase = PREPARE_VALUE;
        break;
    }
    case PREPARE_VALUE: {
        prepare->outcome = tb_symbol_table_value_step(prepare->value, max_bytes);
        if (prepare->outcome != TB_SYMBOL_SUCCESS)
            break;
        TbSymbolTableValueView_t entry;
        uint64_t                 address;
        if (!tb_symbol_table_value_view(prepare->value, &entry)) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        prepare->outcome = location_outcome(
            tb_symbol_location_address(prepare->expression, prepare->root, &entry, &address));
        if (prepare->outcome == TB_SYMBOL_SUCCESS) {
            prepare->view.indexed         = true;
            prepare->view.address_offset  = entry.entry.offset;
            prepare->view.address_bytes   = entry.entry.table.address_bytes;
            prepare->view.address_section_bytes =
                prepare->directory.entries[prepare->view.address_section].header.bytes;
            prepare->outcome = TB_SYMBOL_PENDING;
            address_ready(prepare, address);
        }
        break;
    }
    case PREPARE_STORAGE:
        storage_step(prepare);
        break;
    case PREPARE_RELOCATIONS: {
        if (prepare->cursor == prepare->directory.count) {
            if (prepare->want_scalar && prepare->view.location.kind == TB_SYMBOL_PREPARE_DATA &&
                prepare->view.location.record.kind == TB_SYMBOL_RECORD_DIE) {
                prepare->scalar = tb_symbol_scalar_type_create(prepare->recipe, prepare->directory,
                    prepare->sources, prepare->semantics, prepare->descriptor, prepare->account);
                if (!prepare->scalar)
                    prepare->outcome = TB_SYMBOL_RESOURCE_FAILURE;
                else
                    prepare->phase = PREPARE_SCALAR;
            } else {
                encode(prepare);
            }
            break;
        }
        TbSymbolElfSection_t section = prepare->directory.entries[prepare->cursor++].header;
        if ((section.type == SHT_REL || section.type == SHT_RELA) && section.bytes &&
            (section.info == prepare->view.location.record.section_index ||
             section.info == prepare->view.address_section))
            prepare->outcome = TB_SYMBOL_UNSUPPORTED;
        break;
    }
    case PREPARE_SCALAR: {
        TbSymbolOutcome_e outcome = tb_symbol_scalar_type_step(prepare->scalar, max_bytes);
        if (outcome == TB_SYMBOL_PENDING)
            break;
        if (outcome == TB_SYMBOL_UNSUPPORTED) {
            encode(prepare);
            break;
        }
        TbSymbolScalarDescription_t scalar;
        if (outcome != TB_SYMBOL_SUCCESS || !tb_symbol_scalar_type_view(prepare->scalar, &scalar)) {
            prepare->outcome = outcome == TB_SYMBOL_SUCCESS ? TB_SYMBOL_MALFORMED : outcome;
            break;
        }
        prepare->view.location.bytes = scalar.schema.bytes;
        TbSymbolElfSection_t storage = prepare->directory.entries[prepare->view.location.section].header;
        if (prepare->view.location.address < storage.address ||
            !tb_symbol_range(prepare->view.location.address - storage.address,
                             scalar.schema.bytes, storage.bytes) ||
            !tb_symbol_scalar_preparation_encode(prepare->view, &scalar, prepare->payload,
                                                 TB_SYMBOL_SCALAR_PREPARATION_BYTES)) {
            prepare->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        prepare->payload_bytes = TB_SYMBOL_SCALAR_PREPARATION_BYTES;
        prepare->phase = PREPARE_DONE;
        prepare->outcome = TB_SYMBOL_SUCCESS;
        break;
    }
    case PREPARE_DONE:
        break;
    }
    if (phase != prepare->phase || before != child_progress(prepare) || phase == PREPARE_SYMBOL ||
        phase == PREPARE_STORAGE || phase == PREPARE_RELOCATIONS || phase == PREPARE_ADDRESS_NAME)
        ++prepare->progress;

    return prepare->outcome;
}


uint64_t tb_symbol_record_prepare_progress(const TbSymbolRecordPrepare_t *prepare)
{
    return prepare ? prepare->progress : 0;
}


TbSymbolFileFailure_t tb_symbol_record_prepare_failure(const TbSymbolRecordPrepare_t *prepare)
{
    if (!prepare)
        return (TbSymbolFileFailure_t) {0};

    TbSymbolFileFailure_t failure = tb_symbol_file_failure(prepare->reader);
    if (failure.reason == TB_SYMBOL_FILE_NONE && prepare->symbols)
        failure = tb_symbol_symbols_failure(prepare->symbols).read;
    if (failure.reason == TB_SYMBOL_FILE_NONE && prepare->tables)
        failure = tb_symbol_tables_failure(prepare->tables).read;
    if (failure.reason == TB_SYMBOL_FILE_NONE && prepare->value)
        failure = tb_symbol_table_value_failure(prepare->value).read;

    return failure;
}


bool tb_symbol_record_prepare_payload(const TbSymbolRecordPrepare_t *prepare, TbSymbolMatchText_t *payload)
{
    if (!prepare || !payload || prepare->outcome != TB_SYMBOL_SUCCESS || prepare->phase != PREPARE_DONE)
        return false;

    *payload = (TbSymbolMatchText_t) {
        .data  = prepare->payload,
        .bytes = prepare->payload_bytes
    };

    return true;
}


bool tb_symbol_record_prepare_discard(TbSymbolRecordPrepare_t *prepare)
{
    if (!prepare)
        return true;
    if (prepare->scalar) {
        if (tb_symbol_scalar_type_discard(prepare->scalar))
            prepare->scalar = NULL;
        return false;
    }
    if (prepare->semantics) {
        if (tb_symbol_dwarf_semantics_discard(prepare->semantics))
            prepare->semantics = NULL;
        return false;
    }

    TbSymbolBudget_t *account = prepare->account;
    tb_symbol_table_value_destroy(prepare->value);
    tb_symbol_tables_destroy(prepare->tables);
    tb_symbol_symbols_destroy(prepare->symbols);
    tb_symbol_file_destroy(prepare->reader);
    free(prepare);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolRecordPrepare_t));

    return true;
}
