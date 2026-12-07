#include "symbol/record_details.h"
#include "symbol/policy.h"
#include "symbol/protocol.h"
#include "symbol/symbols.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    DETAILS_ELF,
    DETAILS_ELF_SELECT,
    DETAILS_ELF_NAME,
    DETAILS_SEMANTICS,
    DETAILS_NAMES,
    DETAILS_CALLABLE,
    DETAILS_PROVENANCE,
    DETAILS_COUNT_SOURCES,
    DETAILS_SOURCE,
    DETAILS_MD5,
    DETAILS_INLINE_COUNT,
    DETAILS_INLINE_BUILD,
    DETAILS_INLINE_SEMANTICS,
    DETAILS_INLINE_SELECT,
    DETAILS_ALLOCATE,
    DETAILS_FIELDS,
    DETAILS_SOURCES,
    DETAILS_RELATIONS,
    DETAILS_INLINE_ENCODE,
    DETAILS_DONE
} DetailPhase_e;

typedef struct inline_proof {
    struct inline_proof      *next;
    TbSymbolDwarfSemantics_t *semantics;
} InlineProof_t;

struct tb_symbol_record_details {
    TbSymbolBudget_t             *account;
    TbSymbolDiscoveryBuild_t      request;
    TbSymbolSectionsView_t        directory;
    const TbSymbolDwarfSources_t *sources;
    TbSymbolDetailView_t          view;
    TbSymbolDwarfSemanticView_t   semantic;
    TbSymbolDwarfProvenanceView_t provenance_view;
    TbSymbolDwarfSemantics_t     *semantics;
    TbSymbolDwarfNames_t         *names;
    TbSymbolDwarfCallable_t      *callable;
    TbSymbolDwarfProvenance_t    *provenance;
    TbSymbolSymbols_t            *symbols;
    TbSymbolFile_t               *reader;
    TbSymbolDetailSource_t       *source_rows;
    TbSymbolGraphView_t           graph;
    TbSymbolInlineDetails_t       inline_details;
    TbSymbolInlineDetail_t       *inline_arena;
    TbSymbolDetailInline_t       *inline_rows;
    InlineProof_t                *inline_proofs;
    size_t                        inline_arena_bytes;
    size_t                        inline_row_bytes;
    size_t                        inline_count;
    uint64_t                      inline_die;
    bool                          inline_started;
    TbSymbolIndexText_t           fields[TB_SYMBOL_DETAIL_FIELDS];
    unsigned char                *elf_name;
    size_t                        elf_name_bytes;
    unsigned char                *payload;
    size_t                        payload_bytes;
    size_t                        source_bytes;
    size_t                        candidate;
    size_t                        derivation;
    size_t                        cursor;
    size_t                        copied;
    size_t                        offset;
    size_t                        relation;
    uint64_t                      progress;
    uint64_t                      child_progress;
    int                           descriptor;
    DetailPhase_e                 phase;
    TbSymbolOutcome_e             outcome;
};

static const unsigned char detail_magic[] = {0x54, 0x42, 0x44, 0x54, 0, 0, 0, 1};


static void *allocate(TbSymbolRecordDetails_t *details, size_t bytes)
{
    if (!bytes || !tb_symbol_budget_reserve(details->account, bytes))
        return NULL;

    void *result = calloc(1, bytes);
    if (!result)
        (void)tb_symbol_budget_release(details->account, bytes);

    return result;
}


static TbSymbolRecordId_t record_id(uint64_t content, TbSymbolReferenceTarget_t record)
{
    return (TbSymbolRecordId_t) {
        .content_id    = content,
        .kind          = TB_SYMBOL_RECORD_DIE,
        .section_index = record.section_index,
        .unit_offset   = record.unit_offset,
        .record_offset = record.record_offset,
    };
}


static void put_record(unsigned char *data, TbSymbolRecordId_t record)
{
    uint64_t fields[] = {record.content_id, record.kind, record.section_index, record.unit_offset,
                         record.record_offset};
    for (size_t i = 0; i < 5; ++i)
        tb_symbol_protocol_put(data + i * 8, fields[i], 8);
}


static bool get_record(const unsigned char *data, TbSymbolRecordId_t *record)
{
    uint64_t kind = tb_symbol_protocol_get(data + 8, 8);
    if (kind > TB_SYMBOL_RECORD_DYNSYM)
        return false;

    TbSymbolRecordId_t candidate = {
        .content_id    = tb_symbol_protocol_get(data, 8),
        .kind          = (TbSymbolRecordKind_e)kind,
        .section_index = tb_symbol_protocol_get(data + 16, 8),
        .unit_offset   = tb_symbol_protocol_get(data + 24, 8),
        .record_offset = tb_symbol_protocol_get(data + 32, 8),
    };
    if (!tb_symbol_record_valid(&candidate))
        return false;

    *record = candidate;

    return true;
}


TbSymbolRecordDetails_t *tb_symbol_record_details_create(TbSymbolDiscoveryBuild_t      request,
                                                         TbSymbolSectionsView_t        directory,
                                                         const TbSymbolDwarfSources_t *sources,
                                                         TbSymbolRecordId_t selected, int descriptor,
                                                         TbSymbolBudget_t *account)
{
    if (!account || !directory.header || !directory.layout || !tb_symbol_record_valid(&selected) ||
        selected.content_id != request.capture.content || descriptor < 0 ||
        (selected.kind == TB_SYMBOL_RECORD_DIE && !sources) || selected.section_index >= directory.count ||
        !directory.entries || !tb_symbol_budget_reserve(account, sizeof(TbSymbolRecordDetails_t))) {
        return NULL;
    }

    TbSymbolRecordDetails_t *details = calloc(1, sizeof(*details));
    if (!details) {
        (void)tb_symbol_budget_release(account, sizeof(*details));
        return NULL;
    }
    details->account            = account;
    details->request            = request;
    details->directory          = directory;
    details->sources            = sources;
    details->descriptor         = descriptor;
    details->view.capture       = request.capture;
    details->view.record        = selected;
    details->view.section_bytes = directory.entries[selected.section_index].header.bytes;
    details->payload_bytes      = TB_SYMBOL_DETAIL_HEADER;
    details->reader             = tb_symbol_file_create(request.capture.backing, descriptor, account);
    if (!details->reader) {
        (void)tb_symbol_record_details_discard(details);
        return NULL;
    }
    if (selected.kind == TB_SYMBOL_RECORD_DIE) {
        details->semantics = tb_symbol_dwarf_semantics_create(
            (TbSymbolDwarfSemanticsRequest_t) {
                .sources = sources,
                .selected =
                    {
                        .backing       = request.capture.backing,
                        .section_index = selected.section_index,
                        .unit_offset   = selected.unit_offset,
                        .record_offset = selected.record_offset,
                        .entry_index   = UINT64_MAX,
                    },
                .associations      = request.associations,
                .association_count = request.association_count,
                .limits            = request.semantics,
            },
            account);
        details->phase = DETAILS_SEMANTICS;
        if (!details->semantics)
            details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    } else {
        details->symbols = tb_symbol_symbols_create(directory,
                                                    (TbSymbolTableSelection_t) {
                                                        .section_index = selected.section_index,
                                                        .descriptor    = descriptor,
                                                    },
                                                    account);
        if (!details->symbols)
            details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    }

    return details;
}


static TbSymbolDwarfNamesRequest_t names_request(const TbSymbolRecordDetails_t *details)
{
    return (TbSymbolDwarfNamesRequest_t) {
        .sources             = details->sources,
        .semantics           = details->semantics,
        .directory           = details->directory,
        .string_section      = details->request.string_section,
        .line_string_section = details->request.line_string_section,
        .offset_section      = details->request.offset_section,
        .descriptor          = details->descriptor,
        .text_bytes          = details->request.text_bytes,
    };
}


static void provenance_begin(TbSymbolRecordDetails_t *details)
{
    TbSymbolDiscoveryBuild_t request = details->request;
    details->provenance              = tb_symbol_dwarf_provenance_create(
        (TbSymbolDwarfProvenanceRequest_t) {
            .metadata     = names_request(details),
            .line_section = request.line_section,
            .line_entries = request.line_entries,
            .line_fields  = request.line_fields,
            .line_rows    = request.line_rows,
            .line_files   = request.line_files,
            .path_bytes   = request.path_bytes,
            .image_directory =
                {
                    .data  = request.image_directory.data,
                    .bytes = request.image_directory.bytes,
                },
        },
        details->account);
    if (!details->provenance)
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    else
        details->phase = DETAILS_PROVENANCE;
}


static void semantics_step(TbSymbolRecordDetails_t *details)
{
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(details->semantics, 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;
    if (status != TB_SYMBOL_SEMANTIC_READY ||
        !tb_symbol_dwarf_semantics_view(details->semantics, &details->semantic)) {
        details->outcome =
            status == TB_SYMBOL_SEMANTIC_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_SEMANTIC_DEPENDENCY || status == TB_SYMBOL_SEMANTIC_UNSUPPORTED
                ? TB_SYMBOL_UNSUPPORTED
                : TB_SYMBOL_MALFORMED;
        return;
    }

    details->view.kind = details->semantic.entity.kind;
    details->view.role = details->semantic.role;
    if (!details->semantic.scopes.node_count) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    details->graph = details->semantic.scopes.nodes[0].relationships;
    details->names = tb_symbol_dwarf_names_create(names_request(details), details->account);
    if (!details->names)
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    else
        details->phase = DETAILS_NAMES;
}


static void names_step(TbSymbolRecordDetails_t *details, size_t max_bytes)
{
    TbSymbolDwarfNamesStatus_e status = tb_symbol_dwarf_names_step(details->names, max_bytes);
    if (status == TB_SYMBOL_DWARF_NAMES_PENDING)
        return;

    TbSymbolDwarfNamesView_t view;
    if ((status != TB_SYMBOL_DWARF_NAMES_READY && status != TB_SYMBOL_DWARF_NAMES_PARTIAL) ||
        !tb_symbol_dwarf_names_view(details->names, &view)) {
        details->outcome =
            status == TB_SYMBOL_DWARF_NAMES_RESOURCE      ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_DWARF_NAMES_OPERATIONAL ? TB_SYMBOL_OPERATIONAL_FAILURE
            : status == TB_SYMBOL_DWARF_NAMES_UNSUPPORTED || status == TB_SYMBOL_DWARF_NAMES_DEPENDENCY
                ? TB_SYMBOL_UNSUPPORTED
                : TB_SYMBOL_MALFORMED;
        return;
    }

    details->view.name_status = (uint64_t)status;
    details->fields[0]        = view.name;
    details->fields[1]        = view.qualified;
    details->fields[2]        = view.linkage;
    if (details->view.kind != TB_SYMBOL_ENTITY_FUNCTION) {
        provenance_begin(details);
        return;
    }

    TbSymbolDwarfCallableRequest_t request;
    tb_symbol_callable_defaults(&request);
    request.type.names             = names_request(details);
    request.type.associations      = details->request.associations;
    request.type.association_count = details->request.association_count;
    request.type.limits            = details->request.semantics;
    details->callable              = tb_symbol_dwarf_callable_create(request, details->account);
    if (!details->callable)
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
    else
        details->phase = DETAILS_CALLABLE;
}


static void callable_step(TbSymbolRecordDetails_t *details, size_t max_bytes)
{
    TbSymbolDwarfCallableStatus_e status = tb_symbol_dwarf_callable_step(details->callable, max_bytes);
    if (status == TB_SYMBOL_DWARF_CALLABLE_PENDING)
        return;

    details->view.signature_status = (uint64_t)status;
    TbSymbolDwarfCallableView_t view;
    if ((status == TB_SYMBOL_DWARF_CALLABLE_READY || status == TB_SYMBOL_DWARF_CALLABLE_PARTIAL) &&
        tb_symbol_dwarf_callable_view(details->callable, &view)) {
        details->fields[TB_SYMBOL_DETAIL_SIGNATURE] = view.signature;
    } else if (status != TB_SYMBOL_DWARF_CALLABLE_UNSUPPORTED) {
        details->outcome = status == TB_SYMBOL_DWARF_CALLABLE_RESOURCE      ? TB_SYMBOL_RESOURCE_FAILURE
                           : status == TB_SYMBOL_DWARF_CALLABLE_OPERATIONAL ? TB_SYMBOL_OPERATIONAL_FAILURE
                           : status == TB_SYMBOL_DWARF_CALLABLE_DEPENDENCY  ? TB_SYMBOL_UNSUPPORTED
                                                                            : TB_SYMBOL_MALFORMED;
        return;
    }
    provenance_begin(details);
}


static void provenance_step(TbSymbolRecordDetails_t *details, size_t max_bytes)
{
    TbSymbolDwarfProvenanceStatus_e status = tb_symbol_dwarf_provenance_step(details->provenance, max_bytes);
    if (status == TB_SYMBOL_PROVENANCE_PENDING)
        return;

    details->view.source_status = (uint64_t)status;
    if (status == TB_SYMBOL_PROVENANCE_UNSUPPORTED) {
        details->phase = DETAILS_INLINE_COUNT;
        return;
    }
    if ((status != TB_SYMBOL_PROVENANCE_READY && status != TB_SYMBOL_PROVENANCE_PARTIAL &&
         status != TB_SYMBOL_PROVENANCE_ABSENT) ||
        !tb_symbol_dwarf_provenance_view(details->provenance, &details->provenance_view)) {
        details->outcome = status == TB_SYMBOL_PROVENANCE_RESOURCE      ? TB_SYMBOL_RESOURCE_FAILURE
                           : status == TB_SYMBOL_PROVENANCE_OPERATIONAL ? TB_SYMBOL_OPERATIONAL_FAILURE
                           : status == TB_SYMBOL_PROVENANCE_DEPENDENCY  ? TB_SYMBOL_UNSUPPORTED
                                                                        : TB_SYMBOL_MALFORMED;
        return;
    }
    details->phase = DETAILS_COUNT_SOURCES;
}


static bool source_candidate(TbSymbolRecordDetails_t *details, TbSymbolDwarfProvenanceCandidate_t *candidate)
{
    if (!tb_symbol_dwarf_provenance_candidate(details->provenance, details->candidate, candidate)) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return false;
    }
    if (candidate->context_available && candidate->context.count > 2) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return false;
    }
    size_t count = candidate->context_available && candidate->context.count ? candidate->context.count : 1;
    if (details->derivation >= count) {
        details->derivation = 0;
        ++details->candidate;
        return false;
    }

    return true;
}


static bool extend_payload(TbSymbolRecordDetails_t *details, size_t bytes)
{
    size_t limit = TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_RESULT_BYTES;
    if (details->payload_bytes > limit || bytes > limit - details->payload_bytes) {
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return false;
    }
    details->payload_bytes += bytes;

    return true;
}


static void count_sources(TbSymbolRecordDetails_t *details)
{
    if (details->candidate == details->provenance_view.candidates) {
        if (details->view.sources > SIZE_MAX / sizeof(*details->source_rows)) {
            details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        if (details->view.sources) {
            details->source_bytes = details->view.sources * sizeof(*details->source_rows);
            details->source_rows  = allocate(details, details->source_bytes);
            if (!details->source_rows) {
                details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
                return;
            }
        }
        details->candidate  = 0;
        details->derivation = 0;
        details->phase      = DETAILS_SOURCE;
        return;
    }

    TbSymbolDwarfProvenanceCandidate_t candidate;
    if (!source_candidate(details, &candidate))
        return;

    size_t bytes = candidate.context_available
                       ? candidate.context.candidates[details->derivation].path.recorded_bytes
                       : 0;
    if (!extend_payload(details, TB_SYMBOL_DETAIL_SOURCE_BYTES) || !extend_payload(details, bytes))
        return;
    ++details->view.sources;
    ++details->derivation;
}


static void source_step(TbSymbolRecordDetails_t *details)
{
    if (details->candidate == details->provenance_view.candidates) {
        details->cursor = 0;
        details->phase  = DETAILS_INLINE_COUNT;
        return;
    }

    TbSymbolDwarfProvenanceCandidate_t candidate;
    if (!source_candidate(details, &candidate))
        return;
    if (!details->source_rows || details->cursor >= details->view.sources) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    TbSymbolDetailSource_t *row = &details->source_rows[details->cursor++];
    *row                        = (TbSymbolDetailSource_t) {
        .owner      = record_id(details->view.capture.content, candidate.owner),
        .line       = candidate.coordinates.line.value,
        .column     = candidate.coordinates.column.value,
        .has_line   = candidate.coordinate_status == TB_SYMBOL_SOURCE_PREPARE_READY,
        .has_column = candidate.coordinate_status == TB_SYMBOL_SOURCE_PREPARE_READY &&
                      candidate.coordinates.column_available,
        .derivation = details->derivation,
        .status     = candidate.status,
        .ambiguous  = candidate.context_available && candidate.context.selected == SIZE_MAX,
        .partial    = candidate.partial || !candidate.context_available,
    };
    if (candidate.context_available) {
        TbSymbolSourcePathView_t path = candidate.context.candidates[details->derivation].path;
        row->path                     = (TbSymbolMatchText_t) {
            .data  = path.recorded,
            .bytes = path.recorded_bytes,
        };
    }
    ++details->derivation;
    if (!candidate.file_available || !candidate.file.md5_available)
        return;

    uint64_t section = candidate.file.line_section;
    if (section >= details->directory.count ||
        candidate.file.md5_offset > details->directory.entries[section].header.bytes ||
        16 > details->directory.entries[section].header.bytes - candidate.file.md5_offset ||
        details->directory.entries[section].header.offset > UINT64_MAX - candidate.file.md5_offset) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (!tb_symbol_file_request(
            details->reader,
            (TbSymbolFileRange_t) {
                .offset = details->directory.entries[section].header.offset + candidate.file.md5_offset,
                .bytes  = 16,
            })) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    details->phase = DETAILS_MD5;
}


static void allocate_payload(TbSymbolRecordDetails_t *details)
{
    if (details->cursor < details->graph.count) {
        const TbSymbolGraphNode_t *node = &details->graph.nodes[details->cursor++];
        for (unsigned i = 0; i < TB_SYMBOL_GRAPH_RELATIONS; ++i) {
            if (node->present & (1U << i)) {
                if (!extend_payload(details, TB_SYMBOL_DETAIL_RELATION_BYTES))
                    return;
                ++details->view.relationships;
            }
        }
        return;
    }
    for (size_t i = 0; i < TB_SYMBOL_DETAIL_FIELDS; ++i) {
        if (details->fields[i].available) {
            if (!extend_payload(details, details->fields[i].text.bytes))
                return;
            details->view.flags     |= 1U << i;
            details->view.fields[i]  = details->fields[i].text;
        }
    }
    details->payload = allocate(details, details->payload_bytes);
    if (!details->payload) {
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }

    unsigned char *data = details->payload;
    memcpy(data, detail_magic, sizeof(detail_magic));
    TbSymbolArtifactCapture_t capture    = details->view.capture;
    uint64_t                  captured[] = {capture.context,
                                            capture.revision,
                                            capture.content,
                                            capture.content_revision,
                                            capture.slot,
                                            capture.backing.bytes,
                                            capture.backing.key.device,
                                            capture.backing.key.inode};
    for (size_t i = 0; i < 8; ++i)
        tb_symbol_protocol_put(data + 8 + i * 8, captured[i], 8);
    put_record(data + 72, details->view.record);
    uint64_t fields[] = {details->view.flags,
                         details->view.kind,
                         details->view.role,
                         details->view.name_status,
                         details->view.signature_status,
                         details->view.source_status,
                         details->view.sources,
                         details->view.relationships,
                         details->view.inline_instances,
                         details->view.fields[0].bytes,
                         details->view.fields[1].bytes,
                         details->view.fields[2].bytes,
                         details->view.fields[3].bytes,
                         details->view.section_bytes};
    for (size_t i = 0; i < sizeof(fields) / sizeof(*fields); ++i)
        tb_symbol_protocol_put(data + 112 + i * 8, fields[i], 8);
    details->cursor = 0;
    details->offset = TB_SYMBOL_DETAIL_HEADER;
    details->phase  = DETAILS_FIELDS;
}


static bool copy_text(TbSymbolRecordDetails_t *details, TbSymbolMatchText_t text, size_t max_bytes)
{
    if (details->copied > text.bytes || (text.bytes && !text.data)) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return false;
    }
    size_t bytes = text.bytes - details->copied;
    if (bytes > max_bytes)
        bytes = max_bytes;
    if (details->offset > details->payload_bytes || bytes > details->payload_bytes - details->offset) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return false;
    }
    if (bytes)
        memcpy(details->payload + details->offset, text.data + details->copied, bytes);
    details->copied += bytes;
    details->offset += bytes;
    if (details->copied != text.bytes)
        return false;

    details->copied = 0;

    return true;
}


static void encode_source(TbSymbolRecordDetails_t *details, size_t max_bytes)
{
    if (details->cursor == details->view.sources) {
        details->cursor = 0;
        details->phase  = DETAILS_RELATIONS;
        return;
    }

    const TbSymbolDetailSource_t *row = &details->source_rows[details->cursor];
    if (!details->relation) {
        if (details->offset > details->payload_bytes ||
            TB_SYMBOL_DETAIL_SOURCE_BYTES > details->payload_bytes - details->offset) {
            details->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        unsigned char *data = details->payload + details->offset;
        put_record(data, row->owner);
        uint64_t flags    = (row->has_line ? 1U : 0U) | (row->has_column ? 2U : 0U) |
                            (row->ambiguous ? 4U : 0U) | (row->partial ? 8U : 0U) |
                            (row->md5_available ? 16U : 0U);
        uint64_t fields[] = {row->line, row->column, row->derivation, row->status, flags, row->path.bytes};
        for (size_t i = 0; i < 6; ++i)
            tb_symbol_protocol_put(data + 40 + i * 8, fields[i], 8);
        memcpy(data + 88, row->md5, sizeof(row->md5));
        details->offset   += TB_SYMBOL_DETAIL_SOURCE_BYTES;
        details->relation  = 1;
        return;
    }
    if (copy_text(details, row->path, max_bytes)) {
        ++details->cursor;
        details->relation = 0;
    }
}


static void encode_relation(TbSymbolRecordDetails_t *details)
{
    if (details->cursor == details->graph.count) {
        details->cursor = 0;
        details->phase  = DETAILS_INLINE_ENCODE;
        return;
    }

    const TbSymbolGraphNode_t *node = &details->graph.nodes[details->cursor];
    if (details->relation >= TB_SYMBOL_GRAPH_RELATIONS) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    unsigned relation = (unsigned)details->relation++;
    if (node->present & (1U << relation)) {
        if (details->offset > details->payload_bytes ||
            TB_SYMBOL_DETAIL_RELATION_BYTES > details->payload_bytes - details->offset) {
            details->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        unsigned char *data = details->payload + details->offset;
        put_record(data, record_id(details->view.capture.content, node->record));
        put_record(data + 40, record_id(details->view.capture.content, node->edges[relation].target));
        tb_symbol_protocol_put(data + 80, node->edges[relation].source.kind, 8);
        details->offset += TB_SYMBOL_DETAIL_RELATION_BYTES;
    }
    if (details->relation == TB_SYMBOL_GRAPH_RELATIONS) {
        details->relation = 0;
        ++details->cursor;
    }
}


static void inline_count(TbSymbolRecordDetails_t *details)
{
    if (details->view.kind != TB_SYMBOL_ENTITY_FUNCTION) {
        details->cursor = 0;
        details->phase  = DETAILS_ALLOCATE;
        return;
    }
    const TbSymbolDwarfSourceView_t *source = &details->semantic.source;
    if (details->inline_die < source->tree.count) {
        if (source->tree.entries[details->inline_die++].tag == 0x1d) {
            if (details->inline_count == details->request.semantics.inline_facts) {
                details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
                return;
            }
            ++details->inline_count;
        }
        return;
    }
    if (!details->inline_count) {
        details->view.flags |= (unsigned)TB_SYMBOL_DETAIL_INLINE_EXAMINED;
        details->cursor      = 0;
        details->phase       = DETAILS_ALLOCATE;
        return;
    }
    if (details->inline_count > SIZE_MAX / sizeof(*details->inline_arena) ||
        details->inline_count > SIZE_MAX / sizeof(*details->inline_rows)) {
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    details->inline_arena_bytes = details->inline_count * sizeof(*details->inline_arena);
    details->inline_row_bytes   = details->inline_count * sizeof(*details->inline_rows);
    details->inline_arena       = allocate(details, details->inline_arena_bytes);
    details->inline_rows        = allocate(details, details->inline_row_bytes);
    if (!details->inline_arena || !details->inline_rows) {
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    TbSymbolInlineDetailsStatus_e status =
        tb_symbol_inline_details_init(&details->inline_details, source->units, source->tree,
                                      source->unit_index, details->inline_arena, details->inline_count);
    if (status != TB_SYMBOL_INLINE_DETAILS_PENDING) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    details->inline_started = true;
    details->phase          = DETAILS_INLINE_BUILD;
}


static void inline_build(TbSymbolRecordDetails_t *details)
{
    TbSymbolReferenceTarget_t need;
    if (tb_symbol_inline_details_need(&details->inline_details, &need)) {
        InlineProof_t *proof = allocate(details, sizeof(*proof));
        if (!proof) {
            details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        proof->next            = details->inline_proofs;
        details->inline_proofs = proof;
        proof->semantics       = tb_symbol_dwarf_semantics_create(
            (TbSymbolDwarfSemanticsRequest_t) {
                .sources           = details->sources,
                .selected          = need,
                .associations      = details->request.associations,
                .association_count = details->request.association_count,
                .limits            = details->request.semantics,
            },
            details->account);
        if (!proof->semantics)
            details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        else
            details->phase = DETAILS_INLINE_SEMANTICS;
        return;
    }
    TbSymbolInlineDetailsStatus_e status = tb_symbol_inline_details_step(&details->inline_details, 256);
    if (status == TB_SYMBOL_INLINE_DETAILS_SCHEMA) {
        TbSymbolAbbrevView_t schema;
        if (!tb_symbol_abbrev_view(details->semantic.source.abbrev, &schema)) {
            details->outcome = TB_SYMBOL_MALFORMED;
            return;
        }
        status = tb_symbol_inline_details_schema(&details->inline_details, &schema);
    }
    if (status == TB_SYMBOL_INLINE_DETAILS_READY || status == TB_SYMBOL_INLINE_DETAILS_PARTIAL) {
        details->view.flags |= (unsigned)TB_SYMBOL_DETAIL_INLINE_EXAMINED;
        details->cursor      = 0;
        details->phase       = DETAILS_INLINE_SELECT;
    } else if (status != TB_SYMBOL_INLINE_DETAILS_PENDING && status != TB_SYMBOL_INLINE_DETAILS_GRAPH &&
               status != TB_SYMBOL_INLINE_DETAILS_SCHEMA) {
        details->outcome =
            status == TB_SYMBOL_INLINE_DETAILS_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_INLINE_DETAILS_UNSUPPORTED || status == TB_SYMBOL_INLINE_DETAILS_DEPENDENCY
                ? TB_SYMBOL_UNSUPPORTED
                : TB_SYMBOL_MALFORMED;
    }
}


static void inline_semantics(TbSymbolRecordDetails_t *details)
{
    InlineProof_t *proof = details->inline_proofs;
    if (!proof || !proof->semantics) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    TbSymbolDwarfSemanticStatus_e status = tb_symbol_dwarf_semantics_step(proof->semantics, 256);
    if (status == TB_SYMBOL_SEMANTIC_PENDING)
        return;

    TbSymbolDwarfSemanticView_t view;
    TbSymbolReferenceTarget_t   need;
    if (status != TB_SYMBOL_SEMANTIC_READY || !tb_symbol_dwarf_semantics_view(proof->semantics, &view) ||
        !view.scopes.node_count || !tb_symbol_inline_details_need(&details->inline_details, &need)) {
        details->outcome =
            status == TB_SYMBOL_SEMANTIC_RESOURCE ? TB_SYMBOL_RESOURCE_FAILURE
            : status == TB_SYMBOL_SEMANTIC_DEPENDENCY || status == TB_SYMBOL_SEMANTIC_UNSUPPORTED
                ? TB_SYMBOL_UNSUPPORTED
                : TB_SYMBOL_MALFORMED;
        return;
    }
    TbSymbolGraphView_t           graph = view.scopes.nodes[0].relationships;
    TbSymbolInlineDetailsStatus_e supplied =
        tb_symbol_inline_details_graph(&details->inline_details, need, TB_SYMBOL_GRAPH_READY, &graph, NULL);
    if (supplied != TB_SYMBOL_INLINE_DETAILS_PENDING) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    details->phase = DETAILS_INLINE_BUILD;
}


static void inline_select(TbSymbolRecordDetails_t *details)
{
    TbSymbolInlineDetailsView_t view;
    if (!tb_symbol_inline_details_view(&details->inline_details, &view)) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (details->cursor == view.count) {
        details->cursor   = 0;
        details->relation = 0;
        details->phase    = DETAILS_ALLOCATE;
        return;
    }
    const TbSymbolInlineDetail_t *instance = &view.instances[details->cursor];
    if (details->relation < instance->relationships.count) {
        TbSymbolRecordId_t id = record_id(details->view.capture.content,
                                          instance->relationships.nodes[details->relation++].record);
        if (!tb_symbol_record_equal(&id, &details->view.record))
            return;
        if (details->view.inline_instances >= details->inline_count || !instance->relationships.count ||
            !extend_payload(details, TB_SYMBOL_DETAIL_INLINE_BYTES)) {
            details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
            return;
        }
        TbSymbolDetailInline_t *row = &details->inline_rows[details->view.inline_instances++];
        row->record                 = record_id(details->view.capture.content, instance->record);
        row->parent                 = record_id(details->view.capture.content, instance->parent);
        row->origin_available       = instance->origin_available;
        if (row->origin_available)
            row->origin = record_id(details->view.capture.content,
                                    instance->relationships.nodes[0].edges[TB_SYMBOL_RELATION_ORIGIN].target);
        for (unsigned i = 0; i < 3; ++i) {
            row->status[i] = instance->coordinates[i].status;
            if (row->status[i] == TB_SYMBOL_CONSTANT_FOUND)
                row->coordinates[i] = instance->coordinates[i].constant.value;
        }
    } else {
        ++details->cursor;
        details->relation = 0;
        return;
    }
    ++details->cursor;
    details->relation = 0;
}


static void inline_encode(TbSymbolRecordDetails_t *details)
{
    if (details->cursor == details->view.inline_instances) {
        details->outcome =
            details->offset == details->payload_bytes ? TB_SYMBOL_SUCCESS : TB_SYMBOL_MALFORMED;
        details->phase = DETAILS_DONE;
        return;
    }
    if (!details->inline_rows || details->cursor >= details->inline_count ||
        details->offset > details->payload_bytes ||
        TB_SYMBOL_DETAIL_INLINE_BYTES > details->payload_bytes - details->offset) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    const TbSymbolDetailInline_t *row  = &details->inline_rows[details->cursor++];
    unsigned char                *data = details->payload + details->offset;
    put_record(data, row->record);
    put_record(data + 40, row->parent);
    put_record(data + 80, row->origin);
    for (size_t i = 0; i < 3; ++i) {
        tb_symbol_protocol_put(data + 120 + i * 8, row->status[i], 8);
        tb_symbol_protocol_put(data + 144 + i * 8, row->coordinates[i], 8);
    }
    tb_symbol_protocol_put(data + 168, row->origin_available ? 1U : 0U, 8);
    details->offset += TB_SYMBOL_DETAIL_INLINE_BYTES;
}


static void elf_select(TbSymbolRecordDetails_t *details)
{
    TbSymbolSymbolsView_t symbols;
    if (!tb_symbol_symbols_view(details->symbols, &symbols) || symbols.kind != details->view.record.kind) {
        details->outcome = TB_SYMBOL_MALFORMED;
        return;
    }
    if (details->cursor == symbols.count) {
        details->outcome = TB_SYMBOL_STALE;
        return;
    }

    const TbSymbolElfEntry_t *entry = &symbols.entries[details->cursor++];
    if (entry->record_offset != details->view.record.record_offset)
        return;

    unsigned type      = ELF64_ST_TYPE(entry->raw.info);
    details->view.kind = type == STT_FUNC                        ? TB_SYMBOL_ENTITY_FUNCTION
                         : type == STT_OBJECT || type == STT_TLS ? TB_SYMBOL_ENTITY_DATA
                                                                 : TB_SYMBOL_ENTITY_OTHER;
    details->view.role = entry->reference == TB_SYMBOL_ELF_REF_UNDEFINED ? TB_SYMBOL_ROLE_DECLARATION
                                                                         : TB_SYMBOL_ROLE_DEFINITION;
    details->cursor    = 0;
    if (!entry->has_name || !entry->name_bytes) {
        details->phase = DETAILS_ALLOCATE;
        return;
    }
    if (entry->name_bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_DETAIL_HEADER) {
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    details->elf_name_bytes = (size_t)entry->name_bytes;
    details->elf_name       = allocate(details, details->elf_name_bytes);
    if (!details->elf_name) {
        details->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }
    details->offset = entry->name_offset;
    details->phase  = DETAILS_ELF_NAME;
}


static void elf_name_step(TbSymbolRecordDetails_t *details, size_t max_bytes)
{
    if (!details->relation) {
        size_t bytes = details->elf_name_bytes - details->copied;
        if (bytes > max_bytes)
            bytes = max_bytes;
        if (!tb_symbol_file_request(details->reader, (TbSymbolFileRange_t) {
                                                         .offset = details->offset + details->copied,
                                                         .bytes  = bytes,
                                                     })) {
            details->outcome = TB_SYMBOL_MALFORMED;
        } else {
            details->relation = 1;
        }
        return;
    }

    TbSymbolOutcome_e outcome = tb_symbol_file_step(details->reader, max_bytes);
    if (outcome == TB_SYMBOL_PENDING)
        return;
    TbSymbolFileView_t view;
    if (outcome != TB_SYMBOL_SUCCESS || !tb_symbol_file_view(details->reader, &view)) {
        details->outcome = outcome == TB_SYMBOL_SUCCESS ? TB_SYMBOL_MALFORMED : outcome;
        return;
    }
    memcpy(details->elf_name + details->copied, view.data, view.bytes);
    details->copied   += view.bytes;
    details->relation  = 0;
    if (details->copied == details->elf_name_bytes) {
        details->fields[0] = (TbSymbolIndexText_t) {
            .text =
                {
                    .data  = details->elf_name,
                    .bytes = details->elf_name_bytes,
                },
            .available = true,
        };
        details->fields[2] = details->fields[0];
        details->copied    = 0;
        details->phase     = DETAILS_ALLOCATE;
    }
}


TbSymbolOutcome_e tb_symbol_record_details_step(TbSymbolRecordDetails_t *details, size_t max_bytes)
{
    if (!details || max_bytes < TB_SYMBOL_DETAIL_HEADER || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_MALFORMED;
    if (details->outcome != TB_SYMBOL_PENDING)
        return details->outcome;

    DetailPhase_e phase      = details->phase;
    size_t        cursor     = details->cursor;
    size_t        copied     = details->copied;
    size_t        offset     = details->offset;
    size_t        relation   = details->relation;
    size_t        candidate  = details->candidate;
    size_t        derivation = details->derivation;
    uint64_t      inline_die = details->inline_die;
    switch (phase) {
    case DETAILS_ELF: {
        TbSymbolOutcome_e outcome = tb_symbol_symbols_step(details->symbols, max_bytes);
        if (outcome == TB_SYMBOL_SUCCESS)
            details->phase = DETAILS_ELF_SELECT;
        else if (outcome != TB_SYMBOL_PENDING)
            details->outcome = outcome;
        break;
    }
    case DETAILS_ELF_SELECT:
        elf_select(details);
        break;
    case DETAILS_ELF_NAME:
        elf_name_step(details, max_bytes);
        break;
    case DETAILS_SEMANTICS:
        semantics_step(details);
        break;
    case DETAILS_NAMES:
        names_step(details, max_bytes);
        break;
    case DETAILS_CALLABLE:
        callable_step(details, max_bytes);
        break;
    case DETAILS_PROVENANCE:
        provenance_step(details, max_bytes);
        break;
    case DETAILS_COUNT_SOURCES:
        count_sources(details);
        break;
    case DETAILS_SOURCE:
        source_step(details);
        break;
    case DETAILS_MD5: {
        TbSymbolOutcome_e outcome = tb_symbol_file_step(details->reader, max_bytes);
        if (outcome == TB_SYMBOL_SUCCESS) {
            TbSymbolFileView_t bytes;
            if (!details->cursor || !tb_symbol_file_view(details->reader, &bytes) || bytes.bytes != 16) {
                details->outcome = TB_SYMBOL_MALFORMED;
            } else {
                TbSymbolDetailSource_t *row = &details->source_rows[details->cursor - 1];
                memcpy(row->md5, bytes.data, sizeof(row->md5));
                row->md5_available = true;
                details->phase     = DETAILS_SOURCE;
            }
        } else if (outcome != TB_SYMBOL_PENDING) {
            details->outcome = outcome;
        }
        break;
    }
    case DETAILS_INLINE_COUNT:
        inline_count(details);
        break;
    case DETAILS_INLINE_BUILD:
        inline_build(details);
        break;
    case DETAILS_INLINE_SEMANTICS:
        inline_semantics(details);
        break;
    case DETAILS_INLINE_SELECT:
        inline_select(details);
        break;
    case DETAILS_INLINE_ENCODE:
        inline_encode(details);
        break;
    case DETAILS_ALLOCATE:
        allocate_payload(details);
        break;
    case DETAILS_FIELDS:
        if (details->cursor == TB_SYMBOL_DETAIL_FIELDS) {
            details->cursor = 0;
            details->phase  = DETAILS_SOURCES;
        } else if (copy_text(details, details->view.fields[details->cursor], max_bytes)) {
            ++details->cursor;
        }
        break;
    case DETAILS_SOURCES:
        encode_source(details, max_bytes);
        break;
    case DETAILS_RELATIONS:
        encode_relation(details);
        break;
    case DETAILS_DONE:
        break;
    }
    uint64_t child =
        tb_symbol_dwarf_provenance_progress(details->provenance) +
        tb_symbol_dwarf_callable_progress(details->callable) +
        tb_symbol_dwarf_names_progress(details->names) +
        tb_symbol_dwarf_semantics_progress(details->semantics) +
        tb_symbol_symbols_progress(details->symbols) + tb_symbol_file_progress(details->reader) +
        tb_symbol_inline_details_progress(&details->inline_details) +
        (details->inline_proofs ? tb_symbol_dwarf_semantics_progress(details->inline_proofs->semantics) : 0);
    if (phase != details->phase || child != details->child_progress || cursor != details->cursor ||
        copied != details->copied || offset != details->offset || relation != details->relation ||
        candidate != details->candidate || derivation != details->derivation ||
        inline_die != details->inline_die)
        ++details->progress;
    details->child_progress = child;

    return details->outcome;
}


bool tb_symbol_record_details_payload(const TbSymbolRecordDetails_t *details, TbSymbolMatchText_t *payload)
{
    if (!details || !payload || details->outcome != TB_SYMBOL_SUCCESS)
        return false;

    *payload = (TbSymbolMatchText_t) {
        .data  = details->payload,
        .bytes = details->payload_bytes,
    };

    return true;
}


uint64_t tb_symbol_record_details_progress(const TbSymbolRecordDetails_t *details)
{
    return details ? details->progress : 0;
}


TbSymbolFileFailure_t tb_symbol_record_details_failure(const TbSymbolRecordDetails_t *details)
{
    TbSymbolFileFailure_t failure = tb_symbol_file_failure(details ? details->reader : NULL);
    if (!details || failure.reason != TB_SYMBOL_FILE_NONE)
        return failure;
    TbSymbolDwarfNamesFailure_t names = tb_symbol_dwarf_names_failure(details->names);
    if (names.read.reason != TB_SYMBOL_FILE_NONE)
        return names.read;
    TbSymbolDwarfProvenanceFailure_t provenance = tb_symbol_dwarf_provenance_failure(details->provenance);
    if (provenance.read.reason != TB_SYMBOL_FILE_NONE)
        return provenance.read;
    if (provenance.line.read.reason != TB_SYMBOL_FILE_NONE)
        return provenance.line.read;
    TbSymbolDwarfCallableFailure_t callable = tb_symbol_dwarf_callable_failure(details->callable);
    if (callable.names.read.reason != TB_SYMBOL_FILE_NONE)
        return callable.names.read;

    return failure;
}


bool tb_symbol_record_details_discard(TbSymbolRecordDetails_t *details)
{
    if (!details)
        return true;

    details->outcome = TB_SYMBOL_CANCELLED;
    if (details->inline_started) {
        tb_symbol_inline_details_discard(&details->inline_details);
        details->inline_started = false;
        return false;
    }
    if (details->inline_proofs) {
        InlineProof_t *proof = details->inline_proofs;
        if (tb_symbol_dwarf_semantics_discard(proof->semantics)) {
            details->inline_proofs = proof->next;
            free(proof);
            (void)tb_symbol_budget_release(details->account, sizeof(*proof));
        }
        return false;
    }
    if (details->provenance) {
        if (tb_symbol_dwarf_provenance_discard(details->provenance))
            details->provenance = NULL;
        return false;
    }
    if (details->callable) {
        if (tb_symbol_dwarf_callable_discard(details->callable))
            details->callable = NULL;
        return false;
    }
    if (details->names) {
        if (tb_symbol_dwarf_names_discard(details->names))
            details->names = NULL;
        return false;
    }
    if (details->semantics) {
        if (tb_symbol_dwarf_semantics_discard(details->semantics))
            details->semantics = NULL;
        return false;
    }

    if (details->inline_arena) {
        free(details->inline_arena);
        (void)tb_symbol_budget_release(details->account, details->inline_arena_bytes);
    }
    if (details->inline_rows) {
        free(details->inline_rows);
        (void)tb_symbol_budget_release(details->account, details->inline_row_bytes);
    }
    tb_symbol_symbols_destroy(details->symbols);
    tb_symbol_file_destroy(details->reader);
    free(details->source_rows);
    if (details->source_rows)
        (void)tb_symbol_budget_release(details->account, details->source_bytes);
    free(details->elf_name);
    if (details->elf_name)
        (void)tb_symbol_budget_release(details->account, details->elf_name_bytes);
    free(details->payload);
    if (details->payload)
        (void)tb_symbol_budget_release(details->account, details->payload_bytes);
    TbSymbolBudget_t *account = details->account;
    free(details);
    (void)tb_symbol_budget_release(account, sizeof(*details));

    return true;
}


bool tb_symbol_detail_header(TbSymbolMatchText_t payload, TbSymbolDetailView_t *view, size_t *offset)
{
    if (!payload.data || !view || !offset || payload.bytes < TB_SYMBOL_DETAIL_HEADER ||
        payload.bytes > TB_SYMBOL_WIRE_MAX_PAYLOAD - TB_SYMBOL_RESULT_BYTES ||
        memcmp(payload.data, detail_magic, sizeof(detail_magic)) != 0) {
        return false;
    }

    const unsigned char *data      = payload.data;
    TbSymbolDetailView_t candidate = {0};
    uint64_t             fields[14];
    for (size_t i = 0; i < 14; ++i)
        fields[i] = tb_symbol_protocol_get(data + 112 + i * 8, 8);
    if (fields[0] > 31 || fields[1] > TB_SYMBOL_ENTITY_INLINE_INSTANCE ||
        fields[2] > TB_SYMBOL_ROLE_INLINE_INSTANCE ||
        fields[6] > payload.bytes / TB_SYMBOL_DETAIL_SOURCE_BYTES ||
        fields[7] > payload.bytes / TB_SYMBOL_DETAIL_RELATION_BYTES ||
        fields[8] > payload.bytes / TB_SYMBOL_DETAIL_INLINE_BYTES ||
        fields[3] > TB_SYMBOL_DWARF_NAMES_CANCELLED || fields[4] > TB_SYMBOL_DWARF_CALLABLE_CANCELLED ||
        fields[5] > TB_SYMBOL_PROVENANCE_CANCELLED ||
        (fields[8] && !(fields[0] & (uint64_t)TB_SYMBOL_DETAIL_INLINE_EXAMINED)) ||
        !get_record(data + 72, &candidate.record) || !fields[13] ||
        candidate.record.record_offset >= fields[13]) {
        return false;
    }
    candidate.capture = (TbSymbolArtifactCapture_t) {
        .context          = tb_symbol_protocol_get(data + 8, 8),
        .revision         = tb_symbol_protocol_get(data + 16, 8),
        .content          = tb_symbol_protocol_get(data + 24, 8),
        .content_revision = tb_symbol_protocol_get(data + 32, 8),
        .slot             = tb_symbol_protocol_get(data + 40, 8),
        .backing =
            {
                .bytes = tb_symbol_protocol_get(data + 48, 8),
                .key =
                    {
                        .device = tb_symbol_protocol_get(data + 56, 8),
                        .inode  = tb_symbol_protocol_get(data + 64, 8),
                    },
            },
    };
    if (!candidate.capture.context || !candidate.capture.revision || !candidate.capture.content_revision ||
        !candidate.capture.slot || candidate.record.content_id != candidate.capture.content)
        return false;

    candidate.section_bytes    = fields[13];
    candidate.flags            = (unsigned)fields[0];
    candidate.kind             = (TbSymbolEntityKind_e)fields[1];
    candidate.role             = (TbSymbolEntityRole_e)fields[2];
    candidate.name_status      = fields[3];
    candidate.signature_status = fields[4];
    candidate.source_status    = fields[5];
    candidate.sources          = (size_t)fields[6];
    candidate.relationships    = (size_t)fields[7];
    candidate.inline_instances = (size_t)fields[8];
    size_t cursor              = TB_SYMBOL_DETAIL_HEADER;
    for (size_t i = 0; i < TB_SYMBOL_DETAIL_FIELDS; ++i) {
        uint64_t bytes = fields[9 + i];
        if (bytes > payload.bytes - cursor || (bytes && !(candidate.flags & (1U << i))))
            return false;
        candidate.fields[i] = (TbSymbolMatchText_t) {
            .data  = data + cursor,
            .bytes = (size_t)bytes,
        };
        cursor += (size_t)bytes;
    }
    *offset = cursor;
    *view   = candidate;

    return true;
}


bool tb_symbol_detail_source(TbSymbolMatchText_t payload, size_t *offset, TbSymbolDetailSource_t *source)
{
    if (!payload.data || !offset || !source || *offset > payload.bytes ||
        TB_SYMBOL_DETAIL_SOURCE_BYTES > payload.bytes - *offset) {
        return false;
    }

    const unsigned char   *data      = payload.data + *offset;
    uint64_t               flags     = tb_symbol_protocol_get(data + 72, 8);
    uint64_t               bytes     = tb_symbol_protocol_get(data + 80, 8);
    uint64_t               status    = tb_symbol_protocol_get(data + 64, 8);
    TbSymbolDetailSource_t candidate = {0};
    if (flags > 31 || status > TB_SYMBOL_PROVENANCE_CANCELLED ||
        bytes > payload.bytes - *offset - TB_SYMBOL_DETAIL_SOURCE_BYTES ||
        !get_record(data, &candidate.owner)) {
        return false;
    }
    candidate.line       = tb_symbol_protocol_get(data + 40, 8);
    candidate.column     = tb_symbol_protocol_get(data + 48, 8);
    candidate.derivation = tb_symbol_protocol_get(data + 56, 8);
    candidate.status     = (TbSymbolDwarfProvenanceStatus_e)status;
    candidate.has_line   = (flags & 1U) != 0;
    candidate.has_column = (flags & 2U) != 0;
    if ((candidate.has_line && !candidate.line) || (candidate.has_column && !candidate.has_line) ||
        candidate.derivation > 1 || candidate.owner.kind != TB_SYMBOL_RECORD_DIE)
        return false;
    candidate.ambiguous     = (flags & 4U) != 0;
    candidate.partial       = (flags & 8U) != 0;
    candidate.md5_available = (flags & 16U) != 0;
    memcpy(candidate.md5, data + 88, sizeof(candidate.md5));
    candidate.path = (TbSymbolMatchText_t) {
        .data  = data + TB_SYMBOL_DETAIL_SOURCE_BYTES,
        .bytes = (size_t)bytes,
    };
    *source  = candidate;
    *offset += TB_SYMBOL_DETAIL_SOURCE_BYTES + (size_t)bytes;

    return true;
}


bool tb_symbol_detail_relation(TbSymbolMatchText_t payload, size_t *offset,
                               TbSymbolDetailRelation_t *relation)
{
    if (!payload.data || !offset || !relation || *offset > payload.bytes ||
        TB_SYMBOL_DETAIL_RELATION_BYTES > payload.bytes - *offset) {
        return false;
    }

    const unsigned char     *data      = payload.data + *offset;
    uint64_t                 kind      = tb_symbol_protocol_get(data + 80, 8);
    TbSymbolDetailRelation_t candidate = {0};
    if (kind > TB_SYMBOL_RELATION_EXTENSION || !get_record(data, &candidate.source) ||
        !get_record(data + 40, &candidate.target) ||
        candidate.source.content_id != candidate.target.content_id ||
        candidate.source.kind != TB_SYMBOL_RECORD_DIE || candidate.target.kind != TB_SYMBOL_RECORD_DIE) {
        return false;
    }
    candidate.kind  = (TbSymbolRelationKind_e)kind;
    *relation       = candidate;
    *offset        += TB_SYMBOL_DETAIL_RELATION_BYTES;

    return true;
}


bool tb_symbol_detail_inline(TbSymbolMatchText_t payload, size_t *offset, TbSymbolDetailInline_t *instance)
{
    if (!payload.data || !offset || !instance || *offset > payload.bytes ||
        TB_SYMBOL_DETAIL_INLINE_BYTES > payload.bytes - *offset) {
        return false;
    }

    const unsigned char   *data      = payload.data + *offset;
    uint64_t               available = tb_symbol_protocol_get(data + 168, 8);
    TbSymbolDetailInline_t candidate = {0};
    if (available > 1 || !get_record(data, &candidate.record) || !get_record(data + 40, &candidate.parent) ||
        candidate.record.kind != TB_SYMBOL_RECORD_DIE || candidate.parent.kind != TB_SYMBOL_RECORD_DIE ||
        candidate.record.content_id != candidate.parent.content_id)
        return false;
    candidate.origin_available = available != 0;
    if (candidate.origin_available &&
        (!get_record(data + 80, &candidate.origin) || candidate.origin.kind != TB_SYMBOL_RECORD_DIE ||
         candidate.origin.content_id != candidate.record.content_id)) {
        return false;
    }
    for (size_t i = 0; i < 3; ++i) {
        uint64_t status = tb_symbol_protocol_get(data + 120 + i * 8, 8);
        if (status > TB_SYMBOL_CONSTANT_INVALID)
            return false;
        candidate.status[i]      = (TbSymbolConstantStatus_e)status;
        candidate.coordinates[i] = tb_symbol_protocol_get(data + 144 + i * 8, 8);
        if (candidate.status[i] != TB_SYMBOL_CONSTANT_FOUND && candidate.coordinates[i])
            return false;
    }
    *instance  = candidate;
    *offset   += TB_SYMBOL_DETAIL_INLINE_BYTES;

    return true;
}
