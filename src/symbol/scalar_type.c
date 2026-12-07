#include "symbol/scalar_type.h"
#include "symbol/dwarf_references.h"
#include "symbol/text.h"

#include <stdlib.h>
#include <string.h>

typedef enum {
    SCALAR_INSPECT,
    SCALAR_REFERENCES,
    SCALAR_RETIRE,
    SCALAR_SEMANTICS,
    SCALAR_ENUMERATORS,
    SCALAR_NAME,
    SCALAR_NAME_BYTES,
    SCALAR_FINISH
} ScalarPhase_e;

struct tb_symbol_scalar_type {
    TbSymbolDiscoveryBuild_t        recipe;
    TbSymbolSectionsView_t          directory;
    const TbSymbolDwarfSources_t   *sources;
    const TbSymbolDwarfSemantics_t *semantic;
    TbSymbolDwarfSemantics_t       *owned;
    TbSymbolDwarfReferences_t      *references;
    TbSymbolDwarfSemanticView_t     selected;
    TbSymbolReferenceTarget_t       next;
    TbSymbolScalarDescription_t     view;
    TbSymbolText_t                 *text;
    TbSymbolFile_t                 *reader;
    TbSymbolBudget_t               *account;
    uint64_t                        cursor;
    uint64_t                        progress;
    uint64_t                        enum_owner;
    bool                            enum_negative[TB_SYMBOL_SCALAR_ENUMS];
    bool                            enumeration;
    bool                            enum_encoding;
    bool                            explicit_byte_order;
    bool                            read_only;
    unsigned                        expected_bytes;
    size_t                          name_bytes;
    int                             descriptor;
    ScalarPhase_e                   phase;
    TbSymbolOutcome_e               outcome;
};

typedef struct {
    uint64_t bits;
    bool     present;
    bool     negative;
} ScalarConstant_t;

/* Only complete constant-class forms are interpreted as layout/encoding facts.
 * A structurally numeric reference, index or address is not a constant. */
static bool constant(TbSymbolDwarfSourceView_t source, TbSymbolDieAttribute_t attribute,
                      uint64_t *bits, bool *negative)
{
    if (attribute.value.form == TB_SYMBOL_FORM_IMPLICIT_CONST) {
        TbSymbolAbbrevView_t schema;
        if (!tb_symbol_abbrev_view(source.abbrev, &schema) ||
            attribute.schema_attribute >= schema.attribute_count)
            return false;
        TbSymbolAbbrevAttribute_t field = schema.attributes[attribute.schema_attribute];
        if (field.name != attribute.name || field.form != TB_SYMBOL_FORM_IMPLICIT_CONST ||
            !field.implicit_fits)
            return false;
        *bits     = (uint64_t)field.implicit_value;
        *negative = field.implicit_value < 0;
        return true;
    }
    uint64_t form = attribute.value.form;
    if (!attribute.value.numeric ||
        (form != TB_SYMBOL_FORM_DATA1 && form != TB_SYMBOL_FORM_DATA2 &&
         form != TB_SYMBOL_FORM_DATA4 && form != TB_SYMBOL_FORM_DATA8 &&
         form != TB_SYMBOL_FORM_UDATA && form != TB_SYMBOL_FORM_SDATA))
        return false;
    *bits     = attribute.value.bits;
    *negative = attribute.value.is_signed && (attribute.value.bits >> 63U);

    return true;
}


static TbSymbolOutcome_e field(TbSymbolDwarfSourceView_t source, TbSymbolAttributeSelection_t selection,
                                ScalarConstant_t *result)
{
    uint64_t die = selection.die_index;
    if (die >= source.tree.count)
        return TB_SYMBOL_MALFORMED;
    TbSymbolDieEntry_t entry = source.tree.entries[die];
    if (!tb_symbol_range(entry.first_attribute, entry.attribute_count, source.tree.attribute_count))
        return TB_SYMBOL_MALFORMED;
    /* This scalar profile does not introduce unbounded per-step attribute scans. */
    if (entry.attribute_count > 16)
        return TB_SYMBOL_UNSUPPORTED;
    result->present = false;
    for (uint64_t i = 0; i < entry.attribute_count; ++i) {
        TbSymbolDieAttribute_t attribute = source.tree.attributes[entry.first_attribute + i];
        if (attribute.name != selection.name)
            continue;
        if (result->present)
            return TB_SYMBOL_MALFORMED;
        result->present = true;
        if (!constant(source, attribute, &result->bits, &result->negative))
            return TB_SYMBOL_UNSUPPORTED;
    }

    return TB_SYMBOL_SUCCESS;
}


static bool layout_field(TbSymbolScalarType_t *type, uint64_t name, uint64_t *value, bool *present)
{
    ScalarConstant_t result = {0};
    type->outcome = field(type->selected.source, (TbSymbolAttributeSelection_t) {
        .die_index = type->selected.selected.entry_index,
        .name      = name
    }, &result);
    *value   = result.bits;
    *present = result.present;
    if (type->outcome == TB_SYMBOL_SUCCESS && result.present && result.negative)
        type->outcome = TB_SYMBOL_MALFORMED;
    if (type->outcome != TB_SYMBOL_SUCCESS)
        return false;
    type->outcome = TB_SYMBOL_PENDING;

    return true;
}


TbSymbolScalarType_t *tb_symbol_scalar_type_create(TbSymbolDiscoveryBuild_t recipe,
    TbSymbolSectionsView_t directory, const TbSymbolDwarfSources_t *sources,
    const TbSymbolDwarfSemantics_t *semantics, int descriptor, TbSymbolBudget_t *account)
{
    TbSymbolDwarfSemanticView_t selected;
    if (!account || !sources || !directory.header || !directory.entries || descriptor < 0 ||
        !tb_symbol_dwarf_semantics_view(semantics, &selected) ||
        !tb_symbol_budget_reserve(account, sizeof(TbSymbolScalarType_t)))
        return NULL;

    TbSymbolScalarType_t *type = calloc(1, sizeof(*type));
    if (!type) {
        (void)tb_symbol_budget_release(account, sizeof(*type));
        return NULL;
    }
    type->recipe          = recipe;
    type->directory       = directory;
    type->sources         = sources;
    type->semantic        = semantics;
    type->selected        = selected;
    type->descriptor      = descriptor;
    type->account         = account;
    type->view.schema.byte_order = directory.header->byte_order;
    type->reader = tb_symbol_file_create(recipe.capture.backing, descriptor, account);
    if (!type->reader) {
        free(type);
        (void)tb_symbol_budget_release(account, sizeof(TbSymbolScalarType_t));
        return NULL;
    }

    return type;
}


static bool reference_begin(TbSymbolScalarType_t *type)
{
    type->references = tb_symbol_dwarf_references_create((TbSymbolDwarfReferencesRequest_t) {
        .sources           = type->sources,
        .semantics         = type->semantic,
        .associations      = type->recipe.associations,
        .association_count = type->recipe.association_count,
        .field             = 0x49
    }, type->account);
    if (!type->references) {
        type->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return false;
    }
    type->phase = SCALAR_REFERENCES;

    return true;
}


static void inspect(TbSymbolScalarType_t *type)
{
    TbSymbolDwarfSemanticView_t view = type->selected;
    TbSymbolReferenceTarget_t target = view.selected;
    if (type->view.count == TB_SYMBOL_SCALAR_TYPES || target.section_index >= type->directory.count) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    TbSymbolRecordId_t record = {
        .content_id    = type->recipe.capture.content,
        .kind          = TB_SYMBOL_RECORD_DIE,
        .section_index = target.section_index,
        .unit_offset   = target.unit_offset,
        .record_offset = target.record_offset
    };
    for (size_t i = 0; i < type->view.count; ++i) {
        if (tb_symbol_record_equal(&type->view.records[i], &record)) {
            type->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
    }
    type->view.records[type->view.count]       = record;
    type->view.section_bytes[type->view.count++] = type->directory.entries[target.section_index].header.bytes;
    if (target.entry_index >= view.source.tree.count) {
        type->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    uint64_t tag = view.source.tree.entries[target.entry_index].tag;
    if (tag == 0x34 || tag == 0x16 || tag == 0x26 || tag == 0x35 || tag == 0x37) {
        if (tag == 0x26)
            type->read_only = true;
        uint64_t bytes = 0;
        bool present = false;
        if (!layout_field(type, 0x0b, &bytes, &present))
            return;
        if (present) {
            if ((bytes != 1 && bytes != 2 && bytes != 4 && bytes != 8) ||
                (type->expected_bytes && type->expected_bytes != bytes)) {
                type->outcome = TB_SYMBOL_UNSUPPORTED;
                return;
            }
            type->expected_bytes = (unsigned)bytes;
        }
        const uint64_t unsupported[] = {0x0c, 0x0d, 0x6b, 0x65};
        for (size_t i = 0; i < sizeof(unsupported) / sizeof(unsupported[0]); ++i) {
            uint64_t value = 0;
            if (!layout_field(type, unsupported[i], &value, &present))
                return;
            if (present) {
                type->outcome = TB_SYMBOL_UNSUPPORTED;
                return;
            }
        }
        (void)reference_begin(type);
        return;
    }
    if (tag != 0x24 && tag != 0x04 && tag != 0x0f) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    uint64_t bytes = 0;
    bool     present = false;
    if (!layout_field(type, 0x0b, &bytes, &present))
        return;
    if (!present && tag == 0x0f && view.source.unit_index < view.source.units.count) {
        TbSymbolUnitEntry_t unit = view.source.units.entries[view.source.unit_index];
        if (unit.header_available)
            bytes = unit.header.address_bytes;
    }
    if ((bytes != 1 && bytes != 2 && bytes != 4 && bytes != 8) ||
        (type->expected_bytes && bytes != type->expected_bytes)) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    type->expected_bytes     = (unsigned)bytes;
    type->view.schema.bytes = (unsigned)bytes;
    uint64_t value = 0;
    if (!layout_field(type, 0x0c, &value, &present))
        return;
    if (present) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    if (!layout_field(type, 0x6b, &value, &present))
        return;
    if (present) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    if (!layout_field(type, 0x0d, &value, &present))
        return;
    if (present && value != bytes * 8) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    if (!layout_field(type, 0x65, &value, &present))
        return;
    if (present && value) {
        if (value > 2) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        TbSymbolByteOrder_e order = value == 1 ? TB_SYMBOL_BIG_ENDIAN : TB_SYMBOL_LITTLE_ENDIAN;
        if (type->explicit_byte_order && type->view.schema.byte_order != order) {
            type->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        type->explicit_byte_order    = true;
        type->view.schema.byte_order = order;
    }
    if (tag == 0x0f) {
        if (!layout_field(type, 0x33, &value, &present))
            return;
        if (type->enumeration || (present && value)) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        type->view.schema.kind = TB_SYMBOL_SCALAR_POINTER;
        type->phase = SCALAR_FINISH;
        return;
    }
    if (!layout_field(type, 0x3e, &value, &present))
        return;
    if (tag == 0x04) {
        if (type->enumeration || (present && value != 5 && value != 6 && value != 7 && value != 8)) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        type->enumeration       = true;
        type->enum_encoding     = present;
        type->view.schema.kind  = TB_SYMBOL_SCALAR_ENUM;
        type->view.schema.enum_signed = present && (value == 5 || value == 6);
        type->enum_owner        = target.entry_index;
        type->cursor            = target.entry_index + 1;
        type->phase             = SCALAR_ENUMERATORS;
        return;
    }
    if (!present) {
        type->outcome = TB_SYMBOL_UNSUPPORTED;
        return;
    }
    if (type->enumeration) {
        if (value != 5 && value != 6 && value != 7 && value != 8) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        bool underlying_signed = value == 5 || value == 6;
        if (type->enum_encoding && type->view.schema.enum_signed != underlying_signed) {
            type->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        type->view.schema.enum_signed = underlying_signed;
    } else {
        type->view.schema.kind = value == 2 ? TB_SYMBOL_SCALAR_BOOLEAN
                                 : value == 5 || value == 6 ? TB_SYMBOL_SCALAR_SIGNED
                                 : value == 7 || value == 8 ? TB_SYMBOL_SCALAR_UNSIGNED
                                 : value == 4 && bytes == 4 ? TB_SYMBOL_SCALAR_BINARY32
                                 : value == 4 && bytes == 8 ? TB_SYMBOL_SCALAR_BINARY64
                                 : TB_SYMBOL_SCALAR_NONE;
        if (!type->view.schema.kind) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
    }
    type->phase = SCALAR_FINISH;
}


static void enumerator(TbSymbolScalarType_t *type)
{
    TbSymbolDwarfSourceView_t source = type->selected.source;
    size_t count = type->view.schema.enumerators;
    for (unsigned step = 0; step < 64 && type->cursor < source.tree.count; ++step) {
        uint64_t index = type->cursor++;
        TbSymbolDieEntry_t entry = source.tree.entries[index];
        if (entry.parent != type->enum_owner || !entry.tag)
            continue;
        if (entry.tag != 0x28 || count == TB_SYMBOL_SCALAR_ENUMS) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        ScalarConstant_t result = {0};
        type->outcome = field(source, (TbSymbolAttributeSelection_t) {
            .die_index = index,
            .name      = 0x1c
        }, &result);
        if (type->outcome != TB_SYMBOL_SUCCESS || !result.present) {
            if (type->outcome == TB_SYMBOL_SUCCESS)
                type->outcome = TB_SYMBOL_UNSUPPORTED;
            return;
        }
        type->outcome = TB_SYMBOL_PENDING;
        type->view.schema.values[count].bits = result.bits;
        type->enum_negative[count] = result.negative;
        type->text = tb_symbol_text_create(type->directory, source.units, source.tree,
            (TbSymbolTextSelection_t) {
                .unit_index          = source.unit_index,
                .die_index           = index,
                .name                = 0x03,
                .string_section      = type->recipe.string_section,
                .line_string_section = type->recipe.line_string_section,
                .offset_section      = type->recipe.offset_section,
                .descriptor          = type->descriptor
            }, type->account);
        if (!type->text)
            type->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        else
            type->phase = SCALAR_NAME;
        return;
    }
    if (type->cursor == source.tree.count) {
        (void)reference_begin(type);
    }
}


static uint64_t child_progress(const TbSymbolScalarType_t *type)
{
    return tb_symbol_dwarf_semantics_progress(type->owned) +
           tb_symbol_dwarf_references_progress(type->references) +
           tb_symbol_text_progress(type->text) + tb_symbol_file_progress(type->reader);
}


TbSymbolOutcome_e tb_symbol_scalar_type_step(TbSymbolScalarType_t *type, size_t max_bytes)
{
    if (!type || max_bytes < 64 || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_MALFORMED;
    if (type->outcome != TB_SYMBOL_PENDING)
        return type->outcome;

    uint64_t before = child_progress(type);
    ScalarPhase_e phase = type->phase;
    uint64_t cursor = type->cursor;
    switch (type->phase) {
    case SCALAR_INSPECT:
        inspect(type);
        break;
    case SCALAR_REFERENCES: {
        TbSymbolDwarfReferencesStatus_e status = tb_symbol_dwarf_references_step(type->references, 256);
        if (status == TB_SYMBOL_DWARF_REFERENCES_PENDING)
            break;
        if (status == TB_SYMBOL_DWARF_REFERENCES_ABSENT && type->enumeration && type->enum_encoding) {
            tb_symbol_dwarf_references_destroy(type->references);
            type->references = NULL;
            type->phase = SCALAR_FINISH;
            break;
        }
        TbSymbolInheritedReferenceView_t view;
        if (status != TB_SYMBOL_DWARF_REFERENCES_FOUND ||
            !tb_symbol_dwarf_references_view(type->references, &view) || !view.count ||
            view.count > TB_SYMBOL_SCALAR_TYPES) {
            type->outcome = status == TB_SYMBOL_DWARF_REFERENCES_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
                            : status == TB_SYMBOL_DWARF_REFERENCES_MALFORMED ||
                              status == TB_SYMBOL_DWARF_REFERENCES_CONFLICT ? TB_SYMBOL_MALFORMED
                            : TB_SYMBOL_UNSUPPORTED;
            break;
        }
        type->next = view.facts[0].target;
        for (size_t i = 1; i < view.count; ++i) {
            if (view.facts[i].target.section_index != type->next.section_index ||
                view.facts[i].target.unit_offset != type->next.unit_offset ||
                view.facts[i].target.record_offset != type->next.record_offset) {
                type->outcome = TB_SYMBOL_UNSUPPORTED;
                return type->outcome;
            }
        }
        tb_symbol_dwarf_references_destroy(type->references);
        type->references = NULL;
        type->phase = SCALAR_RETIRE;
        break;
    }
    case SCALAR_RETIRE:
        if (type->owned && !tb_symbol_dwarf_semantics_discard(type->owned))
            break;
        type->owned = tb_symbol_dwarf_semantics_create((TbSymbolDwarfSemanticsRequest_t) {
            .sources           = type->sources,
            .selected          = type->next,
            .associations      = type->recipe.associations,
            .association_count = type->recipe.association_count,
            .limits            = type->recipe.semantics
        }, type->account);
        if (!type->owned)
            type->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        else {
            type->semantic = type->owned;
            type->phase = SCALAR_SEMANTICS;
        }
        break;
    case SCALAR_SEMANTICS: {
        TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(type->owned, 256);
        if (status == TB_SYMBOL_SEMANTIC_PENDING)
            break;
        if (status == TB_SYMBOL_SEMANTIC_READY &&
            tb_symbol_dwarf_semantics_view(type->owned, &type->selected))
            type->phase = SCALAR_INSPECT;
        else
            type->outcome = status == TB_SYMBOL_SEMANTIC_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
                            : status == TB_SYMBOL_SEMANTIC_MALFORMED || status == TB_SYMBOL_SEMANTIC_CONFLICT
                                ? TB_SYMBOL_MALFORMED : TB_SYMBOL_UNSUPPORTED;
        break;
    }
    case SCALAR_ENUMERATORS:
        enumerator(type);
        break;
    case SCALAR_NAME: {
        TbSymbolTextOutcome_e status = tb_symbol_text_step(type->text, max_bytes);
        if (status == TB_SYMBOL_TEXT_PENDING)
            break;
        TbSymbolTextView_t view;
        if (status != TB_SYMBOL_TEXT_FOUND || !tb_symbol_text_view(type->text, &view)) {
            type->outcome = status == TB_SYMBOL_TEXT_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
                            : status == TB_SYMBOL_TEXT_OPERATIONAL ? TB_SYMBOL_OPERATIONAL_FAILURE
                            : status == TB_SYMBOL_TEXT_MALFORMED || status == TB_SYMBOL_TEXT_CONFLICT
                                ? TB_SYMBOL_MALFORMED : TB_SYMBOL_UNSUPPORTED;
            break;
        }
        if (!view.text.bytes || view.text.bytes >= TB_SYMBOL_SCALAR_NAME ||
            view.text.section_index >= type->directory.count) {
            type->outcome = TB_SYMBOL_UNSUPPORTED;
            break;
        }
        uint64_t offset;
        if (!tb_symbol_add(type->directory.entries[view.text.section_index].header.offset,
                            view.text.offset, &offset) ||
            !tb_symbol_file_request(type->reader, (TbSymbolFileRange_t) {
                .offset = offset,
                .bytes  = (size_t)view.text.bytes
            })) {
            type->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        type->name_bytes = (size_t)view.text.bytes;
        type->phase = SCALAR_NAME_BYTES;
        break;
    }
    case SCALAR_NAME_BYTES: {
        TbSymbolOutcome_e status = tb_symbol_file_step(type->reader, max_bytes);
        if (status == TB_SYMBOL_PENDING)
            break;
        TbSymbolFileView_t bytes;
        if (status != TB_SYMBOL_SUCCESS || !tb_symbol_file_view(type->reader, &bytes) ||
            bytes.bytes != type->name_bytes || memchr(bytes.data, 0, bytes.bytes)) {
            type->outcome = status == TB_SYMBOL_SUCCESS ? TB_SYMBOL_MALFORMED : status;
            break;
        }
        size_t index = type->view.schema.enumerators++;
        memcpy(type->view.schema.values[index].name, bytes.data, bytes.bytes);
        type->view.schema.values[index].name[bytes.bytes] = 0;
        tb_symbol_text_destroy(type->text);
        type->text = NULL;
        type->phase = SCALAR_ENUMERATORS;
        break;
    }
    case SCALAR_FINISH: {
        unsigned bits = type->view.schema.bytes * 8;
        if (bits != 8 && bits != 16 && bits != 32 && bits != 64) {
            type->outcome = TB_SYMBOL_MALFORMED;
            break;
        }
        uint64_t mask = bits == 64 ? UINT64_MAX : (UINT64_C(1) << bits) - 1;
        for (size_t i = 0; i < type->view.schema.enumerators; ++i) {
            uint64_t value = type->view.schema.values[i].bits;
            uint64_t limit = type->view.schema.enum_signed ? (UINT64_C(1) << (bits - 1)) : mask;
            uint64_t magnitude = type->enum_negative[i] ? UINT64_C(0) - value : value;
            if ((type->enum_negative[i] && !type->view.schema.enum_signed) ||
                magnitude > limit - (type->view.schema.enum_signed && !type->enum_negative[i] ? 1 : 0)) {
                type->outcome = TB_SYMBOL_MALFORMED;
                return type->outcome;
            }
            type->view.schema.values[i].bits &= mask;
        }
        type->view.schema.read_only = type->read_only;
        type->outcome = tb_symbol_scalar_schema(&type->view.schema) ? TB_SYMBOL_SUCCESS : TB_SYMBOL_MALFORMED;
        break;
    }
    }

    if (before != child_progress(type) || phase != type->phase || cursor != type->cursor ||
        phase == SCALAR_RETIRE)
        ++type->progress;

    return type->outcome;
}


bool tb_symbol_scalar_type_view(const TbSymbolScalarType_t *type, TbSymbolScalarDescription_t *view)
{
    if (!type || !view || type->outcome != TB_SYMBOL_SUCCESS)
        return false;
    *view = type->view;

    return true;
}


uint64_t tb_symbol_scalar_type_progress(const TbSymbolScalarType_t *type)
{
    return type ? type->progress : 0;
}


bool tb_symbol_scalar_type_discard(TbSymbolScalarType_t *type)
{
    if (!type)
        return true;
    tb_symbol_text_destroy(type->text);
    type->text = NULL;
    tb_symbol_dwarf_references_destroy(type->references);
    type->references = NULL;
    if (type->owned && !tb_symbol_dwarf_semantics_discard(type->owned))
        return false;
    tb_symbol_file_destroy(type->reader);
    TbSymbolBudget_t *account = type->account;
    free(type);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolScalarType_t));

    return true;
}
