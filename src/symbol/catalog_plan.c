#include "symbol/catalog_plan.h"
#include "symbol/protocol.h"

#include <elf.h>
#include <stdlib.h>
#include <string.h>

enum { PLAN_ABBREVIATION, PLAN_STRINGS, PLAN_LINE_STRINGS, PLAN_OFFSETS, PLAN_LINES, PLAN_ROLES };

struct tb_symbol_catalog_plan {
    TbSymbolBudget_t       *account;
    TbSymbolSectionsView_t  directory;
    TbSymbolFile_t         *reader;
    TbSymbolCatalogRecipe_t recipe;
    uint64_t                roles[PLAN_ROLES];
    unsigned                seen;
    uint64_t                section;
    size_t                  association;
    size_t                  info;
    size_t                  info_count;
    uint64_t                progress;
    bool                    reading;
    TbSymbolOutcome_e       outcome;
};

static const unsigned char recipe_magic[] = {0x54, 0x42, 0x43, 0x50, 0, 0, 0, 1};


TbSymbolCatalogPlan_t *tb_symbol_catalog_plan_create(TbSymbolSectionsView_t directory, int descriptor,
                                                     TbSymbolBudget_t *account)
{
    if (!account || !directory.header || !directory.layout ||
        directory.count > SIZE_MAX / sizeof(*directory.entries) || (directory.count && !directory.entries) ||
        !tb_symbol_budget_reserve(account, sizeof(TbSymbolCatalogPlan_t))) {
        return NULL;
    }

    TbSymbolCatalogPlan_t *plan = calloc(1, sizeof(*plan));
    if (!plan) {
        (void)tb_symbol_budget_release(account, sizeof(*plan));
        return NULL;
    }

    plan->account   = account;
    plan->directory = directory;
    plan->recipe    = (TbSymbolCatalogRecipe_t) {
        .section_count       = directory.count,
        .object_type         = directory.header->object_type,
        .machine             = directory.header->machine,
        .address_bytes       = directory.header->address_bytes,
        .byte_order          = directory.header->byte_order,
        .names               = directory.names,
        .string_section      = UINT64_MAX,
        .line_string_section = UINT64_MAX,
        .offset_section      = UINT64_MAX,
        .line_section        = UINT64_MAX,
    };
    for (size_t i = 0; i < PLAN_ROLES; ++i)
        plan->roles[i] = UINT64_MAX;

    if (directory.names != TB_SYMBOL_SECTION_NAMES_AVAILABLE) {
        plan->recipe.limitations = TB_SYMBOL_CATALOG_NAMES_UNEXAMINED;
        plan->outcome            = TB_SYMBOL_SUCCESS;
        return plan;
    }

    plan->reader = tb_symbol_file_create(directory.backing, descriptor, account);
    if (!plan->reader) {
        tb_symbol_catalog_plan_destroy(plan);
        return NULL;
    }

    return plan;
}


static void role(TbSymbolCatalogPlan_t *plan, unsigned index)
{
    unsigned bit = 1U << index;
    if (plan->seen & bit) {
        plan->roles[index]        = UINT64_MAX;
        plan->recipe.limitations |= (unsigned)TB_SYMBOL_CATALOG_ROLE_CONFLICT;
    } else {
        plan->roles[index]  = plan->section;
        plan->seen         |= bit;
    }
}


static void classify(TbSymbolCatalogPlan_t *plan, TbSymbolFileView_t name)
{
    static const char *const roles[] = {".debug_abbrev", ".debug_str", ".debug_line_str",
                                        ".debug_str_offsets", ".debug_line"};
    char                     text[20];
    if (name.bytes >= sizeof(text)) {
        plan->outcome = TB_SYMBOL_MALFORMED;
        return;
    }

    memcpy(text, name.data, name.bytes);
    text[name.bytes] = 0;
    if (strncmp(text, ".zdebug_", 8) == 0 ||
        (strncmp(text, ".debug_", 7) == 0 &&
         (plan->directory.entries[plan->section].header.flags & SHF_COMPRESSED))) {
        plan->recipe.limitations |= (unsigned)TB_SYMBOL_CATALOG_COMPRESSED;
    }

    for (unsigned i = 0; i < PLAN_ROLES; ++i) {
        if (strcmp(text, roles[i]) == 0)
            role(plan, i);
    }
    bool info = strcmp(text, ".debug_info") == 0;
    if (!info && strcmp(text, ".debug_types") != 0)
        return;

    size_t count = plan->recipe.selection_count;
    if (count >= TB_SYMBOL_CATALOG_PLAN_SCOPES) {
        plan->outcome = TB_SYMBOL_RESOURCE_FAILURE;
        return;
    }

    plan->recipe.selections[count] = (TbSymbolDwarfSourceSelection_t) {
        .section_index  = plan->section,
        .abbrev_section = UINT64_MAX,
        .kind           = info ? TB_SYMBOL_DWARF_INFO : TB_SYMBOL_DWARF_TYPES,
    };
    ++plan->recipe.selection_count;
    if (info) {
        plan->info = count;
        ++plan->info_count;
    }
}


TbSymbolOutcome_e tb_symbol_catalog_plan_step(TbSymbolCatalogPlan_t *plan, size_t max_bytes)
{
    if (!plan || max_bytes < 64 || max_bytes > TB_SYMBOL_FILE_WINDOW_BYTES)
        return TB_SYMBOL_MALFORMED;
    if (plan->outcome != TB_SYMBOL_PENDING)
        return plan->outcome;

    if (plan->reading) {
        uint64_t          before  = tb_symbol_file_progress(plan->reader);
        TbSymbolOutcome_e outcome = tb_symbol_file_step(plan->reader, max_bytes);
        if (outcome == TB_SYMBOL_SUCCESS) {
            TbSymbolFileView_t name;
            if (!tb_symbol_file_view(plan->reader, &name))
                plan->outcome = TB_SYMBOL_MALFORMED;
            else
                classify(plan, name);
            plan->reading = false;
            ++plan->section;
            ++plan->progress;
        } else if (outcome != TB_SYMBOL_PENDING) {
            plan->outcome = outcome;
        } else if (before != tb_symbol_file_progress(plan->reader)) {
            ++plan->progress;
        }
        return plan->outcome;
    }

    if (plan->section < plan->directory.count) {
        const TbSymbolSectionEntry_t *entry = &plan->directory.entries[plan->section];
        /* No supported role exceeds this complete spelling. The directory has
         * already proved name framing, so unrelated long names need no reread. */
        if (!entry->has_name || !entry->name_bytes || entry->name_bytes > 19) {
            ++plan->section;
        } else if (!tb_symbol_file_request(plan->reader, (TbSymbolFileRange_t) {
                                                             .offset = entry->name_offset,
                                                             .bytes  = (size_t)entry->name_bytes,
                                                         })) {
            plan->outcome = TB_SYMBOL_MALFORMED;
        } else {
            plan->reading = true;
        }
        ++plan->progress;
        return plan->outcome;
    }

    size_t index = plan->association;
    if (index < plan->recipe.selection_count) {
        TbSymbolDwarfSourceSelection_t *selection = &plan->recipe.selections[index];
        selection->abbrev_section                 = plan->roles[PLAN_ABBREVIATION];
        if (selection->abbrev_section == UINT64_MAX)
            plan->recipe.limitations |= (unsigned)TB_SYMBOL_CATALOG_MISSING_ABBREVIATION;

        if (selection->kind == TB_SYMBOL_DWARF_INFO || plan->info_count == 1) {
            plan->recipe.associations[plan->recipe.association_count++] = (TbSymbolDwarfInfoAssociation_t) {
                .source_scope = index,
                .info_scope   = selection->kind == TB_SYMBOL_DWARF_INFO ? index : plan->info,
            };
        }
        ++plan->association;
    } else {
        plan->recipe.string_section      = plan->roles[PLAN_STRINGS];
        plan->recipe.line_string_section = plan->roles[PLAN_LINE_STRINGS];
        plan->recipe.offset_section      = plan->roles[PLAN_OFFSETS];
        plan->recipe.line_section        = plan->roles[PLAN_LINES];
        plan->outcome                    = TB_SYMBOL_SUCCESS;
    }
    ++plan->progress;

    return plan->outcome;
}


bool tb_symbol_catalog_plan_view(const TbSymbolCatalogPlan_t *plan, TbSymbolCatalogRecipe_t *recipe)
{
    if (!plan || !recipe || plan->outcome != TB_SYMBOL_SUCCESS)
        return false;

    *recipe = plan->recipe;

    return true;
}


TbSymbolFileFailure_t tb_symbol_catalog_plan_failure(const TbSymbolCatalogPlan_t *plan)
{
    return tb_symbol_file_failure(plan ? plan->reader : NULL);
}


uint64_t tb_symbol_catalog_plan_progress(const TbSymbolCatalogPlan_t *plan)
{
    return plan ? plan->progress : 0;
}


void tb_symbol_catalog_plan_destroy(TbSymbolCatalogPlan_t *plan)
{
    if (!plan)
        return;

    TbSymbolBudget_t *account = plan->account;
    tb_symbol_file_destroy(plan->reader);
    free(plan);
    (void)tb_symbol_budget_release(account, sizeof(*plan));
}


static bool recipe_valid(const TbSymbolCatalogRecipe_t *recipe)
{
    if (!recipe || recipe->selection_count > TB_SYMBOL_CATALOG_PLAN_SCOPES ||
        recipe->association_count > recipe->selection_count ||
        (unsigned)recipe->names > TB_SYMBOL_SECTION_NAMES_COMPRESSED ||
        (recipe->limitations & ~UINT32_C(15)) || recipe->machine > UINT16_MAX ||
        (recipe->object_type != ET_EXEC && recipe->object_type != ET_DYN) ||
        (recipe->address_bytes != 4 && recipe->address_bytes != 8) ||
        (recipe->byte_order != TB_SYMBOL_LITTLE_ENDIAN && recipe->byte_order != TB_SYMBOL_BIG_ENDIAN)) {
        return false;
    }

    const uint64_t roles[] = {recipe->string_section, recipe->line_string_section, recipe->offset_section,
                              recipe->line_section};
    for (size_t i = 0; i < sizeof(roles) / sizeof(*roles); ++i) {
        if (roles[i] != UINT64_MAX && roles[i] >= recipe->section_count)
            return false;
    }
    for (size_t i = 0; i < recipe->selection_count; ++i) {
        const TbSymbolDwarfSourceSelection_t *selection = &recipe->selections[i];
        if (selection->section_index >= recipe->section_count ||
            (i && selection->section_index <= recipe->selections[i - 1].section_index) ||
            (selection->abbrev_section != UINT64_MAX && selection->abbrev_section >= recipe->section_count) ||
            (unsigned)selection->kind > TB_SYMBOL_DWARF_TYPES) {
            return false;
        }
    }
    for (size_t i = 0; i < recipe->association_count; ++i) {
        const TbSymbolDwarfInfoAssociation_t *association = &recipe->associations[i];
        if (association->source_scope >= recipe->selection_count ||
            association->info_scope >= recipe->selection_count ||
            (i && association->source_scope <= recipe->associations[i - 1].source_scope) ||
            recipe->selections[association->info_scope].kind != TB_SYMBOL_DWARF_INFO ||
            (recipe->selections[association->source_scope].kind == TB_SYMBOL_DWARF_INFO &&
             association->source_scope != association->info_scope)) {
            return false;
        }
    }

    return true;
}


size_t tb_symbol_catalog_recipe_bytes(const TbSymbolCatalogRecipe_t *recipe)
{
    return recipe_valid(recipe)
               ? TB_SYMBOL_CATALOG_PLAN_HEADER + recipe->selection_count * 24 + recipe->association_count * 16
               : 0;
}


bool tb_symbol_catalog_recipe_encode(const TbSymbolCatalogRecipe_t *recipe, void *output, size_t bytes)
{
    size_t needed = tb_symbol_catalog_recipe_bytes(recipe);
    if (!output || !needed || bytes != needed)
        return false;

    unsigned char *data     = output;
    const uint64_t fields[] = {recipe->limitations,       recipe->names,          recipe->selection_count,
                               recipe->association_count, recipe->string_section, recipe->line_string_section,
                               recipe->offset_section,    recipe->line_section,   recipe->section_count,
                               recipe->object_type,       recipe->machine,        recipe->address_bytes,
                               recipe->byte_order};
    memcpy(data, recipe_magic, sizeof(recipe_magic));
    for (size_t i = 0; i < sizeof(fields) / sizeof(*fields); ++i)
        tb_symbol_protocol_put(data + 8 + i * 8, fields[i], 8);

    size_t offset = TB_SYMBOL_CATALOG_PLAN_HEADER;
    for (size_t i = 0; i < recipe->selection_count; ++i) {
        tb_symbol_protocol_put(data + offset, recipe->selections[i].section_index, 8);
        tb_symbol_protocol_put(data + offset + 8, recipe->selections[i].abbrev_section, 8);
        tb_symbol_protocol_put(data + offset + 16, recipe->selections[i].kind, 8);
        offset += 24;
    }
    for (size_t i = 0; i < recipe->association_count; ++i) {
        tb_symbol_protocol_put(data + offset, recipe->associations[i].source_scope, 8);
        tb_symbol_protocol_put(data + offset + 8, recipe->associations[i].info_scope, 8);
        offset += 16;
    }

    return true;
}


bool tb_symbol_catalog_recipe_decode(const void *input, size_t bytes, TbSymbolCatalogRecipe_t *recipe)
{
    if (!input || !recipe || bytes < TB_SYMBOL_CATALOG_PLAN_HEADER ||
        memcmp(input, recipe_magic, sizeof(recipe_magic)) != 0) {
        return false;
    }

    const unsigned char *data         = input;
    uint64_t             flags        = tb_symbol_protocol_get(data + 8, 8);
    uint64_t             names        = tb_symbol_protocol_get(data + 16, 8);
    uint64_t             count        = tb_symbol_protocol_get(data + 24, 8);
    uint64_t             associations = tb_symbol_protocol_get(data + 32, 8);
    if (flags > 15 || names > TB_SYMBOL_SECTION_NAMES_COMPRESSED || count > TB_SYMBOL_CATALOG_PLAN_SCOPES ||
        associations > count || bytes != TB_SYMBOL_CATALOG_PLAN_HEADER + count * 24 + associations * 16) {
        return false;
    }

    TbSymbolCatalogRecipe_t candidate = {
        .limitations         = (unsigned)flags,
        .names               = (TbSymbolSectionNames_e)names,
        .selection_count     = (size_t)count,
        .association_count   = (size_t)associations,
        .string_section      = tb_symbol_protocol_get(data + 40, 8),
        .line_string_section = tb_symbol_protocol_get(data + 48, 8),
        .offset_section      = tb_symbol_protocol_get(data + 56, 8),
        .line_section        = tb_symbol_protocol_get(data + 64, 8),
        .section_count       = tb_symbol_protocol_get(data + 72, 8),
        .object_type         = tb_symbol_protocol_get(data + 80, 8),
        .machine             = tb_symbol_protocol_get(data + 88, 8),
        .address_bytes       = tb_symbol_protocol_get(data + 96, 8),
        .byte_order          = tb_symbol_protocol_get(data + 104, 8),
    };
    size_t offset = TB_SYMBOL_CATALOG_PLAN_HEADER;
    for (size_t i = 0; i < candidate.selection_count; ++i) {
        uint64_t kind = tb_symbol_protocol_get(data + offset + 16, 8);
        if (kind > TB_SYMBOL_DWARF_TYPES)
            return false;
        candidate.selections[i] = (TbSymbolDwarfSourceSelection_t) {
            .section_index  = tb_symbol_protocol_get(data + offset, 8),
            .abbrev_section = tb_symbol_protocol_get(data + offset + 8, 8),
            .kind           = (TbSymbolDwarfSection_e)kind,
        };
        offset += 24;
    }
    for (size_t i = 0; i < candidate.association_count; ++i) {
        uint64_t source = tb_symbol_protocol_get(data + offset, 8);
        uint64_t info   = tb_symbol_protocol_get(data + offset + 8, 8);
        if (source >= candidate.selection_count || info >= candidate.selection_count)
            return false;
        candidate.associations[i] = (TbSymbolDwarfInfoAssociation_t) {
            .source_scope = (size_t)source,
            .info_scope   = (size_t)info,
        };
        offset += 16;
    }
    if (!recipe_valid(&candidate))
        return false;

    *recipe = candidate;

    return true;
}
