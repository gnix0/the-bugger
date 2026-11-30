#include "symbol/policy.h"

void tb_symbol_frontend_limits_defaults(TbSymbolFrontendLimits_t *limits)
{
    if (!limits)
        return;

    *limits = (TbSymbolFrontendLimits_t) {
        .results = {
            .members      = 128,
            .recipe_bytes = (size_t)1024 * 1024
        },
        .scopes = {
            .primaries = 64,
            .captures  = 128
        },
        .evidence = {
            .facts        = 16384,
            .builds       = 64,
            .claims       = 256,
            .dependencies = 256
        },
        .companions = {
            .facts       = 256,
            .inspections = 64,
            .attachments = 64,
            .scopes      = 8192
        }
    };
}


static TbSymbolDwarfSemanticLimits_t semantic_limits(void)
{
    return (TbSymbolDwarfSemanticLimits_t) {
        .scope_nodes        = 4096,
        .scope_edges        = 16384,
        .relationship_nodes = 4096,
        .inline_facts       = 4096
    };
}


void tb_symbol_discovery_defaults(TbSymbolDiscoveryBuild_t *request)
{
    if (!request)
        return;

    *request = (TbSymbolDiscoveryBuild_t) {
        .entry_limit     = 65536,
        .index_bytes     = (size_t)32 * 1024 * 1024,
        .temporary_bytes = (size_t)128 * 1024 * 1024,
        .sources = {
            .scopes        = 64,
            .units         = 4096,
            .abbreviations = 4096,
            .dies          = 262144,
            .attributes    = 1048576
        },
        .semantics           = semantic_limits(),
        .text_bytes          = (size_t)1024 * 1024,
        .line_entries        = 131072,
        .line_fields         = 262144,
        .line_rows           = 262144,
        .line_files          = 65536,
        .path_bytes          = 8192,
        .string_section      = UINT64_MAX,
        .line_string_section = UINT64_MAX,
        .offset_section      = UINT64_MAX,
        .line_section        = UINT64_MAX
    };
}


void tb_symbol_callable_defaults(TbSymbolDwarfCallableRequest_t *request)
{
    if (!request)
        return;

    *request = (TbSymbolDwarfCallableRequest_t) {
        .type = {
            .names = {
                .text_bytes          = (size_t)1024 * 1024,
                .string_section      = UINT64_MAX,
                .line_string_section = UINT64_MAX,
                .offset_section      = UINT64_MAX,
                .descriptor          = -1
            },
            .limits = semantic_limits(),
            .nodes  = 4096
        },
        .parameters           = 1024,
        .relationship_records = 4096,
        .signature_bytes      = (size_t)1024 * 1024
    };
}
