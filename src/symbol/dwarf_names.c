#include "symbol/dwarf_names.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    TbSymbolInheritedTextFact_t  *facts;
    TbSymbolInheritedTextView_t   view;
    TbSymbolInheritedTextStatus_e status;
    size_t                       bytes;
    bool                         complete;
} NameSlot_t;

typedef enum {
    NAMES_ALLOCATE,
    NAMES_BEGIN_TEXT,
    NAMES_TEXT,
    NAMES_LOOKUP,
    NAMES_ADOPT,
    NAMES_FINISH_TEXT,
    NAMES_BEGIN_QUALIFIED,
    NAMES_QUALIFIED,
    NAMES_LANGUAGE,
    NAMES_SIZE,
    NAMES_COMPONENT,
    NAMES_REQUEST,
    NAMES_READ,
    NAMES_COPY
} NamesPhase_e;

typedef enum {
    NAMES_TEXT_SOURCE,
    NAMES_LANGUAGE_SOURCE
} NamesLookup_e;

struct tb_symbol_dwarf_names {
    TbSymbolDwarfNamesRequest_t  request;
    TbSymbolBudget_t           *construction;
    TbSymbolDwarfSemanticView_t semantic;
    TbSymbolDwarfNamesView_t    view;
    TbSymbolDwarfNamesFailure_t failure;
    NameSlot_t                *slots;
    TbSymbolInheritedText_t    *text;
    TbSymbolQualified_t        *qualified;
    TbSymbolConstant_t          language;
    TbSymbolDwarfSourceLookup_t lookup;
    TbSymbolDwarfSourceView_t   source;
    TbSymbolInheritedTextView_t adopting;
    TbSymbolFile_t             *reader;
    TbSymbolFileView_t          read;
    TbSymbolStringView_t        component;
    unsigned char             *buffer;
    size_t                     slot_count;
    size_t                     slot_bytes;
    size_t                     active_slot;
    size_t                     adopted;
    size_t                     retiring_slot;
    size_t                     buffer_bytes;
    size_t                     lengths[3];
    size_t                     offsets[3];
    bool                       available[3];
    unsigned                   field;
    size_t                     node;
    size_t                     next_node;
    size_t                     parts;
    uint64_t                   prefix_bytes;
    size_t                     destination;
    size_t                     copied;
    size_t                     read_copied;
    uint64_t                   file_offset;
    uint64_t                   progress;
    NamesPhase_e               phase;
    NamesLookup_e              purpose;
    TbSymbolDwarfNamesStatus_e  status;
    bool                       field_started;
    bool                       qualification_active;
    bool                       retiring;
};

static bool same_capture(TbSymbolArtifactCapture_t left, TbSymbolArtifactCapture_t right)
{
    return left.context == right.context && left.revision == right.revision &&
        left.content == right.content && left.content_revision == right.content_revision &&
        left.slot == right.slot && left.backing.bytes == right.backing.bytes &&
        left.backing.key.device == right.backing.key.device &&
        left.backing.key.inode == right.backing.key.inode;
}


static void fail(TbSymbolDwarfNames_t *names, TbSymbolDwarfNamesStatus_e status,
    TbSymbolDwarfNamesStage_e stage)
{
    names->status        = status;
    names->failure.stage = stage;
    names->failure.slot  = names->active_slot;
}


static bool dependencies(const TbSymbolDwarfNames_t *names)
{
    TbSymbolDwarfSemanticView_t semantic;
    TbSymbolArtifactCapture_t capture;
    return tb_symbol_dwarf_semantics_view(names->request.semantics, &semantic) &&
        tb_symbol_dwarf_sources_capture(names->request.sources, &capture) &&
        same_capture(capture, names->view.capture) && same_capture(semantic.capture, capture);
}


TbSymbolDwarfNames_t *tb_symbol_dwarf_names_create(TbSymbolDwarfNamesRequest_t request,
    TbSymbolBudget_t *construction)
{
    TbSymbolDwarfSemanticView_t semantic;
    TbSymbolArtifactCapture_t capture;
    const TbSymbolSectionsView_t *directory = &request.directory;
    if (!construction || !request.text_bytes || request.descriptor < 0 ||
        !tb_symbol_dwarf_semantics_view(request.semantics, &semantic) ||
        !tb_symbol_dwarf_sources_capture(request.sources, &capture) ||
        !same_capture(capture, semantic.capture) ||
        !directory->header || !directory->layout || !directory->entries ||
        directory->count != directory->layout->sections.count ||
        directory->backing.bytes != directory->header->file_bytes ||
        directory->backing.bytes != capture.backing.bytes ||
        directory->backing.key.device != capture.backing.key.device ||
        directory->backing.key.inode != capture.backing.key.inode ||
        !semantic.scopes.node_count || semantic.scopes.node_count == SIZE_MAX) {
        return NULL;
    }
    uint64_t roles[] = {request.string_section, request.line_string_section, request.offset_section};
    for (size_t i = 0; i < sizeof(roles) / sizeof(*roles); ++i) {
        if (roles[i] != UINT64_MAX && (!roles[i] || roles[i] >= directory->count))
            return NULL;
    }
    if (!tb_symbol_budget_reserve(construction, sizeof(TbSymbolDwarfNames_t)))
        return NULL;

    TbSymbolDwarfNames_t *names = calloc(1, sizeof(*names));
    if (!names) {
        (void)tb_symbol_budget_release(construction, sizeof(TbSymbolDwarfNames_t));
        return NULL;
    }

    names->request                   = request;
    names->construction              = construction;
    names->semantic                  = semantic;
    names->view.capture               = capture;
    names->view.selected              = semantic.selected;
    names->view.qualification_status = TB_SYMBOL_QUALIFIED_PENDING;

    return names;
}


static void allocate(TbSymbolDwarfNames_t *names)
{
    size_t count = names->semantic.scopes.node_count + 1;
    if (!count || count > SIZE_MAX / sizeof(*names->slots)) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return;
    }
    size_t bytes = count * sizeof(*names->slots);
    if (!tb_symbol_budget_reserve(names->construction, bytes)) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return;
    }

    names->slot_bytes = bytes;
    names->slots = calloc(count, sizeof(*names->slots));
    if (!names->slots) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return;
    }
    names->slot_count = count;
    names->phase      = NAMES_BEGIN_TEXT;
}


static void begin_text(TbSymbolDwarfNames_t *names)
{
    bool   linkage = names->active_slot == names->semantic.scopes.node_count;
    size_t node    = linkage ? 0 : names->active_slot;

    names->failure.record = names->semantic.scopes.nodes[node].record;
    names->text = tb_symbol_inherited_text_create(names->request.directory,
        names->semantic.scopes.nodes[node].relationships, (TbSymbolInheritedTextSelection_t) {
            .name                = linkage ? 0x6e : 0x03,
            .string_section      = names->request.string_section,
            .line_string_section = names->request.line_string_section,
            .offset_section      = names->request.offset_section,
            .descriptor          = names->request.descriptor
        }, names->construction);
    if (!names->text) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return;
    }
    names->phase = NAMES_TEXT;
}


static void start_lookup(TbSymbolDwarfNames_t *names, TbSymbolReferenceTarget_t record, NamesLookup_e purpose)
{
    names->failure.record = record;
    names->purpose        = purpose;
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_record_init(&names->lookup,
        names->request.sources, record);
    if (status != TB_SYMBOL_REFERENCE_PENDING) {
        names->failure.lookup = status;
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_SOURCE);
        return;
    }
    names->phase = NAMES_LOOKUP;
}


static TbSymbolDwarfNamesStatus_e text_status(TbSymbolInheritedTextStatus_e status)
{
    switch (status) {
        case TB_SYMBOL_INHERITED_TEXT_CONFLICT:    return TB_SYMBOL_DWARF_NAMES_CONFLICT;
        case TB_SYMBOL_INHERITED_TEXT_DEPENDENCY:  return TB_SYMBOL_DWARF_NAMES_DEPENDENCY;
        case TB_SYMBOL_INHERITED_TEXT_UNSUPPORTED: return TB_SYMBOL_DWARF_NAMES_UNSUPPORTED;
        case TB_SYMBOL_INHERITED_TEXT_MALFORMED:   return TB_SYMBOL_DWARF_NAMES_MALFORMED;
        case TB_SYMBOL_INHERITED_TEXT_RESOURCE:    return TB_SYMBOL_DWARF_NAMES_RESOURCE;
        case TB_SYMBOL_INHERITED_TEXT_OPERATIONAL: return TB_SYMBOL_DWARF_NAMES_OPERATIONAL;
        default:                                 return TB_SYMBOL_DWARF_NAMES_INVALID;
    }
}


static bool text_step(TbSymbolDwarfNames_t *names, size_t max_bytes)
{
    TbSymbolInheritedTextNeed_t need;
    if (tb_symbol_inherited_text_need(names->text, &need)) {
        start_lookup(names, need.source.record, NAMES_TEXT_SOURCE);
        return true;
    }

    uint64_t before = tb_symbol_inherited_text_progress(names->text);
    TbSymbolInheritedTextStatus_e status = tb_symbol_inherited_text_step(names->text, max_bytes);
    if (status == TB_SYMBOL_INHERITED_TEXT_PENDING || status == TB_SYMBOL_INHERITED_TEXT_SOURCE)
        return before != tb_symbol_inherited_text_progress(names->text);
    if (status == TB_SYMBOL_INHERITED_TEXT_ABSENT) {
        names->slots[names->active_slot].status = status;
        names->phase = NAMES_FINISH_TEXT;
        return true;
    }
    if (status != TB_SYMBOL_INHERITED_TEXT_FOUND) {
        names->failure.text_status = status;
        names->failure.text = tb_symbol_inherited_text_failure(names->text);
        fail(names, text_status(status), TB_SYMBOL_DWARF_NAMES_TEXT);
        return true;
    }

    (void)tb_symbol_inherited_text_view(names->text, &names->adopting);
    size_t count = names->adopting.count;
    if (!count || !names->adopting.facts || count > SIZE_MAX / sizeof(TbSymbolInheritedTextFact_t)) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_TEXT);
        return true;
    }
    size_t bytes = count * sizeof(TbSymbolInheritedTextFact_t);
    if (!tb_symbol_budget_reserve(names->construction, bytes)) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return true;
    }

    NameSlot_t *slot = &names->slots[names->active_slot];
    slot->bytes = bytes;
    slot->facts = malloc(bytes);
    if (!slot->facts) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return true;
    }
    slot->view     = names->adopting;
    slot->status   = status;
    names->adopted = 0;
    names->phase   = NAMES_ADOPT;

    return true;
}


static void lookup_step(TbSymbolDwarfNames_t *names)
{
    TbSymbolReferenceStatus_e status = tb_symbol_dwarf_source_lookup_step(&names->lookup, 1);
    if (status == TB_SYMBOL_REFERENCE_PENDING)
        return;
    if (status != TB_SYMBOL_REFERENCE_FOUND) {
        names->failure.lookup = status;
        fail(names, status == TB_SYMBOL_REFERENCE_COVERAGE || status == TB_SYMBOL_REFERENCE_UNSUPPORTED ?
            TB_SYMBOL_DWARF_NAMES_UNSUPPORTED : status == TB_SYMBOL_REFERENCE_INVALID ?
            TB_SYMBOL_DWARF_NAMES_INVALID : TB_SYMBOL_DWARF_NAMES_DEPENDENCY, TB_SYMBOL_DWARF_NAMES_SOURCE);
        return;
    }

    TbSymbolReferenceTarget_t record;
    (void)tb_symbol_dwarf_source_lookup_view(&names->lookup, &names->source, &record);
    if (names->purpose == NAMES_TEXT_SOURCE) {
        TbSymbolInheritedTextStatus_e supplied = tb_symbol_inherited_text_source(names->text,
            &names->source.units, &names->source.tree, names->source.unit_index);
        if (supplied == TB_SYMBOL_INHERITED_TEXT_INVALID) {
            names->failure.text_status = supplied;
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_TEXT);
            return;
        }
        names->phase = NAMES_TEXT;
    } else {
        if (record.entry_index != 0 || tb_symbol_constant_init(&names->language, names->source.tree,
            record.entry_index, TB_SYMBOL_CONSTANT_LANGUAGE) != TB_SYMBOL_CONSTANT_PENDING) {
            names->failure.language_status = TB_SYMBOL_CONSTANT_INVALID;
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_LANGUAGE);
            return;
        }
        names->phase = NAMES_LANGUAGE;
    }
}


static void adopt(TbSymbolDwarfNames_t *names)
{
    NameSlot_t *slot = &names->slots[names->active_slot];
    if (names->adopted == names->adopting.count) {
        slot->view.facts = slot->facts;
        names->phase = NAMES_FINISH_TEXT;
        return;
    }

    slot->facts[names->adopted] = names->adopting.facts[names->adopted];
    ++names->adopted;
}


static void finish_text(TbSymbolDwarfNames_t *names)
{
    tb_symbol_inherited_text_destroy(names->text);
    names->text = NULL;
    names->slots[names->active_slot].complete = true;
    if (names->qualification_active) {
        NameSlot_t *slot = &names->slots[names->active_slot];
        if (tb_symbol_qualified_name(names->qualified, slot->status, &slot->view) ==
            TB_SYMBOL_QUALIFIED_INVALID) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_QUALIFICATION);
            return;
        }
        names->phase = NAMES_QUALIFIED;
    } else if (!names->active_slot) {
        names->active_slot = names->semantic.scopes.node_count;
        names->phase = NAMES_BEGIN_TEXT;
    } else {
        names->phase = NAMES_BEGIN_QUALIFIED;
    }
}


static void begin_qualified(TbSymbolDwarfNames_t *names)
{
    names->qualified = tb_symbol_qualified_create(names->request.directory, names->semantic.scopes,
        names->request.descriptor, names->construction);
    if (!names->qualified) {
        fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
        return;
    }
    names->qualification_active = true;
    names->phase = NAMES_QUALIFIED;
}


static TbSymbolDwarfNamesStatus_e qualification_status(TbSymbolQualifiedStatus_e status)
{
    switch (status) {
        case TB_SYMBOL_QUALIFIED_CONFLICT:    return TB_SYMBOL_DWARF_NAMES_CONFLICT;
        case TB_SYMBOL_QUALIFIED_DEPENDENCY:  return TB_SYMBOL_DWARF_NAMES_DEPENDENCY;
        case TB_SYMBOL_QUALIFIED_MALFORMED:   return TB_SYMBOL_DWARF_NAMES_MALFORMED;
        case TB_SYMBOL_QUALIFIED_RESOURCE:    return TB_SYMBOL_DWARF_NAMES_RESOURCE;
        case TB_SYMBOL_QUALIFIED_OPERATIONAL: return TB_SYMBOL_DWARF_NAMES_OPERATIONAL;
        default:                             return TB_SYMBOL_DWARF_NAMES_INVALID;
    }
}


static bool qualified_step(TbSymbolDwarfNames_t *names, size_t max_bytes)
{
    TbSymbolQualifiedNeed_t need;
    if (tb_symbol_qualified_need(names->qualified, &need)) {
        if (need.kind == TB_SYMBOL_QUALIFIED_LANGUAGE) {
            start_lookup(names, need.record, NAMES_LANGUAGE_SOURCE);
        } else if (need.node_index >= names->semantic.scopes.node_count) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_QUALIFICATION);
        } else {
            names->active_slot = need.node_index;
            NameSlot_t *slot = &names->slots[names->active_slot];
            if (!slot->complete) {
                names->phase = NAMES_BEGIN_TEXT;
            } else if (tb_symbol_qualified_name(names->qualified, slot->status, &slot->view) ==
                       TB_SYMBOL_QUALIFIED_INVALID) {
                fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_QUALIFICATION);
            }
        }
        return true;
    }

    uint64_t before = tb_symbol_qualified_progress(names->qualified);
    TbSymbolQualifiedStatus_e status = tb_symbol_qualified_step(names->qualified, max_bytes);
    if (status == TB_SYMBOL_QUALIFIED_PENDING || status == TB_SYMBOL_QUALIFIED_SOURCE)
        return before != tb_symbol_qualified_progress(names->qualified);

    names->view.qualification_status = status;
    if (status == TB_SYMBOL_QUALIFIED_READY) {
        (void)tb_symbol_qualified_view(names->qualified, &names->view.qualification);
    } else {
        names->view.qualification_failure = tb_symbol_qualified_failure(names->qualified);
    }
    if (status != TB_SYMBOL_QUALIFIED_READY && status != TB_SYMBOL_QUALIFIED_UNNAMED &&
        status != TB_SYMBOL_QUALIFIED_UNSUPPORTED) {
        names->failure.qualification_status = status;
        names->failure.qualification = tb_symbol_qualified_failure(names->qualified);
        fail(names, qualification_status(status), TB_SYMBOL_DWARF_NAMES_QUALIFICATION);
        return true;
    }
    names->phase = NAMES_SIZE;

    return true;
}


static void language_step(TbSymbolDwarfNames_t *names)
{
    TbSymbolConstantStatus_e status;
    if (names->language.status == TB_SYMBOL_CONSTANT_SCHEMA) {
        TbSymbolAbbrevView_t schema;
        (void)tb_symbol_abbrev_view(names->source.abbrev, &schema);
        status = tb_symbol_constant_schema(&names->language, &schema);
    } else {
        status = tb_symbol_constant_step(&names->language, 256);
    }
    if (status == TB_SYMBOL_CONSTANT_PENDING || status == TB_SYMBOL_CONSTANT_SCHEMA)
        return;

    TbSymbolConstantView_t value = {0};
    if (status == TB_SYMBOL_CONSTANT_FOUND)
        (void)tb_symbol_constant_view(&names->language, &value);
    names->failure.language_status = status;
    (void)tb_symbol_constant_selection(&names->language, &names->failure.language);
    if (tb_symbol_qualified_language(names->qualified, status, &value) == TB_SYMBOL_QUALIFIED_INVALID) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_LANGUAGE);
        return;
    }
    names->phase = NAMES_QUALIFIED;
}


static void size_text(TbSymbolDwarfNames_t *names)
{
    NameSlot_t *ordinary = &names->slots[0];
    NameSlot_t *linkage = &names->slots[names->semantic.scopes.node_count];
    names->available[TB_SYMBOL_INDEX_NAME] = ordinary->status == TB_SYMBOL_INHERITED_TEXT_FOUND;
    names->available[TB_SYMBOL_INDEX_LINKAGE] = linkage->status == TB_SYMBOL_INHERITED_TEXT_FOUND;
    names->available[TB_SYMBOL_INDEX_QUALIFIED] =
        names->view.qualification_status == TB_SYMBOL_QUALIFIED_READY;
    uint64_t lengths[3] = {0};
    if (names->available[TB_SYMBOL_INDEX_NAME])
        lengths[TB_SYMBOL_INDEX_NAME] = ordinary->view.facts[0].text.text.bytes;
    if (names->available[TB_SYMBOL_INDEX_LINKAGE])
        lengths[TB_SYMBOL_INDEX_LINKAGE] = linkage->view.facts[0].text.text.bytes;
    if (names->available[TB_SYMBOL_INDEX_QUALIFIED]) {
        const TbSymbolQualifiedView_t *qualified = &names->view.qualification;
        if (!qualified->count || !qualified->nodes || !qualified->nodes[0].complete ||
            !qualified->nodes[0].part_count || qualified->nodes[0].part_count > qualified->count) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
            return;
        }
        lengths[TB_SYMBOL_INDEX_QUALIFIED] = qualified->nodes[0].bytes;
    }

    size_t bytes = 0;
    for (unsigned i = 0; i < 3; ++i) {
        if (bytes > names->request.text_bytes || lengths[i] > SIZE_MAX - bytes ||
            lengths[i] > names->request.text_bytes - bytes) {
            fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
            return;
        }
        names->lengths[i] = (size_t)lengths[i];
        names->offsets[i] = bytes;
        bytes += names->lengths[i];
    }
    if (bytes) {
        if (!tb_symbol_budget_reserve(names->construction, bytes)) {
            fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
            return;
        }
        names->buffer_bytes = bytes;
        names->buffer = malloc(bytes);
        if (!names->buffer) {
            fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
            return;
        }
        names->reader = tb_symbol_file_create(names->view.capture.backing, names->request.descriptor,
            names->construction);
        if (!names->reader) {
            fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_ALLOCATION);
            return;
        }
    }
    names->view.name_provenance    = ordinary->view;
    names->view.linkage_provenance = linkage->view;
    names->phase = NAMES_COMPONENT;
}


static TbSymbolIndexText_t field(const TbSymbolDwarfNames_t *names, unsigned index)
{
    return (TbSymbolIndexText_t) {
        .text = {
            .data  = names->lengths[index] ? names->buffer + names->offsets[index] : NULL,
            .bytes = names->lengths[index]
        },
        .available = names->available[index]
    };
}


static void complete(TbSymbolDwarfNames_t *names)
{
    names->view.name      = field(names, TB_SYMBOL_INDEX_NAME);
    names->view.qualified = field(names, TB_SYMBOL_INDEX_QUALIFIED);
    names->view.linkage   = field(names, TB_SYMBOL_INDEX_LINKAGE);
    names->status = names->view.qualification_status == TB_SYMBOL_QUALIFIED_UNSUPPORTED ?
        TB_SYMBOL_DWARF_NAMES_PARTIAL : TB_SYMBOL_DWARF_NAMES_READY;
}


static void next_component(TbSymbolDwarfNames_t *names)
{
    if (names->field == TB_SYMBOL_INDEX_QUALIFIED && names->parts) {
        names->node = names->next_node;
    } else {
        ++names->field;
        names->field_started = false;
    }
    names->phase = NAMES_COMPONENT;
}


static void component(TbSymbolDwarfNames_t *names)
{
    if (names->field == 3) {
        complete(names);
        return;
    }
    if (!names->available[names->field] || !names->lengths[names->field]) {
        ++names->field;
        names->field_started = false;
        return;
    }

    uint64_t prefix = 0;
    unsigned separator = 0;
    if (names->field == TB_SYMBOL_INDEX_QUALIFIED) {
        const TbSymbolQualifiedView_t *qualified = &names->view.qualification;
        if (!names->field_started) {
            names->node          = 0;
            names->parts         = qualified->nodes[0].part_count;
            names->prefix_bytes  = names->lengths[names->field];
            names->field_started = true;
        }
        if (names->node >= qualified->count) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
            return;
        }
        const TbSymbolQualifiedNode_t *node = &qualified->nodes[names->node];
        if (!node->complete || !node->name.facts || !node->name.count || !node->part_count ||
            node->part_count != names->parts || node->bytes != names->prefix_bytes) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
            return;
        }
        names->component = node->name.facts[0].text.text;
        names->next_node = node->parent_node;
        if (node->parent_node != SIZE_MAX) {
            if (node->parent_node >= qualified->count ||
                !qualified->nodes[node->parent_node].complete ||
                qualified->nodes[node->parent_node].part_count >= node->part_count ||
                qualified->nodes[node->parent_node].part_count != node->part_count - 1) {
                fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
                return;
            }
            prefix = qualified->nodes[node->parent_node].bytes;
            separator = 2;
        } else if (node->part_count != 1) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
            return;
        }
        if (prefix > node->bytes || separator > node->bytes - prefix ||
            names->component.bytes != node->bytes - prefix - separator) {
            fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
            return;
        }
        --names->parts;
        names->prefix_bytes = prefix;
    } else {
        size_t slot = names->field == TB_SYMBOL_INDEX_NAME ? 0 : names->semantic.scopes.node_count;
        names->component = names->slots[slot].view.facts[0].text.text;
    }

    size_t offset = names->offsets[names->field];
    if (offset > names->buffer_bytes || prefix > names->buffer_bytes - offset ||
        separator > names->buffer_bytes - offset - (size_t)prefix ||
        names->component.bytes > names->buffer_bytes - offset - (size_t)prefix - separator) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
        return;
    }
    names->destination = offset + (size_t)prefix + separator;
    if (separator) {
        names->buffer[names->destination - 2] = ':';
        names->buffer[names->destination - 1] = ':';
    }

    const TbSymbolStringView_t *text = &names->component;
    if (!text->section_index || text->section_index >= names->request.directory.count ||
        text->backing.bytes != names->view.capture.backing.bytes ||
        text->backing.key.device != names->view.capture.backing.key.device ||
        text->backing.key.inode != names->view.capture.backing.key.inode) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
        return;
    }
    const TbSymbolElfSection_t *section = &names->request.directory.entries[text->section_index].header;
    if (!tb_symbol_range(text->offset, text->bytes, section->bytes) ||
        !tb_symbol_add(section->offset, text->offset, &names->file_offset) ||
        !tb_symbol_range(names->file_offset, text->bytes, names->view.capture.backing.bytes)) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_RECIPE);
        return;
    }
    names->copied = 0;
    if (!text->bytes)
        next_component(names);
    else
        names->phase = NAMES_REQUEST;
}


static void request_read(TbSymbolDwarfNames_t *names, size_t max_bytes)
{
    if (names->copied >= names->component.bytes) {
        next_component(names);
        return;
    }
    uint64_t remaining = names->component.bytes - names->copied;
    size_t bytes = remaining < max_bytes ? (size_t)remaining : max_bytes;
    uint64_t offset;
    if (!bytes || !tb_symbol_add(names->file_offset, names->copied, &offset) ||
        !tb_symbol_file_request(names->reader, (TbSymbolFileRange_t) {
            .offset = offset,
            .bytes  = bytes
        })) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_READ);
        return;
    }
    names->phase = NAMES_READ;
}


static bool read_step(TbSymbolDwarfNames_t *names, size_t max_bytes)
{
    uint64_t before = tb_symbol_file_progress(names->reader);
    TbSymbolOutcome_e status = tb_symbol_file_step(names->reader, max_bytes);
    if (status == TB_SYMBOL_PENDING)
        return before != tb_symbol_file_progress(names->reader);
    if (status != TB_SYMBOL_SUCCESS) {
        names->failure.read = tb_symbol_file_failure(names->reader);
        fail(names, status == TB_SYMBOL_RESOURCE_FAILURE ? TB_SYMBOL_DWARF_NAMES_RESOURCE :
            TB_SYMBOL_DWARF_NAMES_OPERATIONAL, TB_SYMBOL_DWARF_NAMES_READ);
        return true;
    }
    (void)tb_symbol_file_view(names->reader, &names->read);
    names->read_copied = 0;
    names->phase = NAMES_COPY;

    return true;
}


static void copy_step(TbSymbolDwarfNames_t *names, size_t max_bytes)
{
    if (names->read_copied > names->read.bytes) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_READ);
        return;
    }

    size_t bytes = names->read.bytes - names->read_copied;
    if (bytes > max_bytes)
        bytes = max_bytes;
    if (!bytes || names->copied > names->component.bytes || bytes > names->component.bytes - names->copied ||
        names->destination > names->buffer_bytes ||
        names->copied > names->buffer_bytes - names->destination ||
        bytes > names->buffer_bytes - names->destination - names->copied) {
        fail(names, TB_SYMBOL_DWARF_NAMES_INVALID, TB_SYMBOL_DWARF_NAMES_READ);
        return;
    }

    memcpy(names->buffer + names->destination + names->copied, names->read.data + names->read_copied, bytes);
    names->copied      += bytes;
    names->read_copied += bytes;
    if (names->read_copied == names->read.bytes)
        names->phase = NAMES_REQUEST;
}


TbSymbolDwarfNamesStatus_e tb_symbol_dwarf_names_step(TbSymbolDwarfNames_t *names, size_t max_bytes)
{
    if (!names || max_bytes < 64 || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_DWARF_NAMES_INVALID;
    if (names->retiring)
        return TB_SYMBOL_DWARF_NAMES_CANCELLED;
    if (!dependencies(names)) {
        fail(names, TB_SYMBOL_DWARF_NAMES_DEPENDENCY, TB_SYMBOL_DWARF_NAMES_SOURCE);
        return names->status;
    }
    if (names->status != TB_SYMBOL_DWARF_NAMES_PENDING)
        return names->status;

    bool progressed = true;
    switch (names->phase) {
        case NAMES_ALLOCATE:        allocate(names); break;
        case NAMES_BEGIN_TEXT:      begin_text(names); break;
        case NAMES_TEXT:            progressed = text_step(names, max_bytes); break;
        case NAMES_LOOKUP:          lookup_step(names); break;
        case NAMES_ADOPT:           adopt(names); break;
        case NAMES_FINISH_TEXT:     finish_text(names); break;
        case NAMES_BEGIN_QUALIFIED: begin_qualified(names); break;
        case NAMES_QUALIFIED:       progressed = qualified_step(names, max_bytes); break;
        case NAMES_LANGUAGE:        language_step(names); break;
        case NAMES_SIZE:            size_text(names); break;
        case NAMES_COMPONENT:       component(names); break;
        case NAMES_REQUEST:         request_read(names, max_bytes); break;
        case NAMES_READ:            progressed = read_step(names, max_bytes); break;
        case NAMES_COPY:            copy_step(names, max_bytes); break;
    }

    if (progressed) {
        if (names->progress == UINT64_MAX)
            fail(names, TB_SYMBOL_DWARF_NAMES_RESOURCE, TB_SYMBOL_DWARF_NAMES_PROGRESS);
        else
            ++names->progress;
    }

    return names->status;
}


bool tb_symbol_dwarf_names_view(const TbSymbolDwarfNames_t *names, TbSymbolDwarfNamesView_t *view)
{
    if (!names || names->retiring || !view ||
        (names->status != TB_SYMBOL_DWARF_NAMES_READY && names->status != TB_SYMBOL_DWARF_NAMES_PARTIAL) ||
        !dependencies(names)) {
        return false;
    }

    *view = names->view;

    return true;
}


TbSymbolDwarfNamesFailure_t tb_symbol_dwarf_names_failure(const TbSymbolDwarfNames_t *names)
{
    return names ? names->failure : (TbSymbolDwarfNamesFailure_t) {0};
}


bool tb_symbol_dwarf_names_cancel(TbSymbolDwarfNames_t *names)
{
    if (!names || names->retiring || names->status != TB_SYMBOL_DWARF_NAMES_PENDING)
        return false;

    names->status = TB_SYMBOL_DWARF_NAMES_CANCELLED;

    return true;
}


uint64_t tb_symbol_dwarf_names_progress(const TbSymbolDwarfNames_t *names)
{
    return names ? names->progress : 0;
}


bool tb_symbol_dwarf_names_discard(TbSymbolDwarfNames_t *names)
{
    if (!names)
        return true;

    if (!names->retiring) {
        names->retiring = true;
        tb_symbol_qualified_destroy(names->qualified);
        tb_symbol_inherited_text_destroy(names->text);
        tb_symbol_file_destroy(names->reader);
        free(names->buffer);
        (void)tb_symbol_budget_release(names->construction, names->buffer_bytes);
        return false;
    }
    if (names->slots && names->retiring_slot < names->slot_count) {
        NameSlot_t *slot = &names->slots[names->retiring_slot++];
        free(slot->facts);
        (void)tb_symbol_budget_release(names->construction, slot->bytes);
        return false;
    }

    TbSymbolBudget_t *construction = names->construction;
    size_t bytes = sizeof(*names) + names->slot_bytes;
    free(names->slots);
    free(names);
    (void)tb_symbol_budget_release(construction, bytes);

    return true;
}
