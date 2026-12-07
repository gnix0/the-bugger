#define _GNU_SOURCE /* NOLINT(bugprone-reserved-identifier) -- Protected local fixtures. */
#include "symbol/catalog_plan.h"
#include "symbol/protocol.h"
#include "../support/check.h"

#include <elf.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    char                   path[64];
    int                    descriptor;
    TbSymbolBudget_t       account;
    TbSymbolElfHeader_t    header;
    TbSymbolElfLayout_t    layout;
    TbSymbolSectionEntry_t entries[80];
    TbSymbolSectionsView_t directory;
} Fixture_t;


static void prepare(Fixture_t *fixture, const char *const *names, size_t count)
{
    memset(fixture, 0, sizeof(*fixture));
    CHECK(count <= sizeof(fixture->entries) / sizeof(*fixture->entries));
    strcpy(fixture->path, "/tmp/tb-catalog-plan-XXXXXX");
    int writer = mkstemp(fixture->path);
    CHECK(writer >= 0);
    uint64_t offset = 0;
    for (size_t i = 0; i < count; ++i) {
        size_t bytes = strlen(names[i]);
        CHECK(write(writer, names[i], bytes + 1) == (ssize_t)(bytes + 1));
        fixture->entries[i] = (TbSymbolSectionEntry_t) {
            .name_offset = offset,
            .name_bytes  = bytes,
            .has_name    = true,
        };
        offset += bytes + 1;
    }
    CHECK(!fchmod(writer, 0400) && !close(writer));
    fixture->descriptor = open(fixture->path, O_RDONLY | O_CLOEXEC);
    struct stat status;
    CHECK(fixture->descriptor >= 0 && !fstat(fixture->descriptor, &status));
    fixture->header = (TbSymbolElfHeader_t) {
        .object_type   = ET_EXEC,
        .machine       = EM_RISCV,
        .address_bytes = 4,
        .byte_order    = TB_SYMBOL_BIG_ENDIAN,
    };
    fixture->directory = (TbSymbolSectionsView_t) {
        .header  = &fixture->header,
        .layout  = &fixture->layout,
        .entries = fixture->entries,
        .count   = count,
        .names   = TB_SYMBOL_SECTION_NAMES_AVAILABLE,
        .backing =
            {
                .key =
                    {
                        .device = (uint64_t)status.st_dev,
                        .inode  = (uint64_t)status.st_ino,
                    },
                .bytes = offset,
            },
    };
    CHECK(tb_symbol_budget_init(&fixture->account, 1024 * 1024));
}


static void cleanup(Fixture_t *fixture)
{
    CHECK(!fixture->account.used);
    CHECK(!close(fixture->descriptor) && !unlink(fixture->path));
}


static TbSymbolOutcome_e finish(TbSymbolCatalogPlan_t *plan)
{
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned i = 0; i < 10000 && outcome == TB_SYMBOL_PENDING; ++i)
        outcome = tb_symbol_catalog_plan_step(plan, 64);
    CHECK(outcome != TB_SYMBOL_PENDING);

    return outcome;
}


static void round_trip(const TbSymbolCatalogRecipe_t *recipe)
{
    unsigned char bytes[TB_SYMBOL_CATALOG_PLAN_HEADER + TB_SYMBOL_CATALOG_PLAN_SCOPES * 40 + 1];
    size_t        count = tb_symbol_catalog_recipe_bytes(recipe);
    CHECK(count && count < sizeof(bytes));
    CHECK(tb_symbol_catalog_recipe_encode(recipe, bytes, count));
    TbSymbolCatalogRecipe_t decoded;
    CHECK(tb_symbol_catalog_recipe_decode(bytes, count, &decoded));
    CHECK(decoded.selection_count == recipe->selection_count && decoded.limitations == recipe->limitations);
    CHECK(decoded.association_count == recipe->association_count &&
          decoded.line_section == recipe->line_section);
    CHECK(tb_symbol_catalog_recipe_bytes(&decoded) == count);
    unsigned char again[sizeof(bytes)];
    CHECK(tb_symbol_catalog_recipe_encode(&decoded, again, count) && !memcmp(bytes, again, count));

    TbSymbolCatalogRecipe_t untouched = decoded;
    CHECK(!tb_symbol_catalog_recipe_decode(bytes, count - 1, &decoded));
    CHECK(!tb_symbol_catalog_recipe_decode(bytes, count + 1, &decoded));
    bytes[7] = 2;
    CHECK(!tb_symbol_catalog_recipe_decode(bytes, count, &decoded));
    bytes[7] = 1;
    tb_symbol_protocol_put(bytes + 24, UINT64_MAX, 8);
    CHECK(!tb_symbol_catalog_recipe_decode(bytes, count, &decoded));
    CHECK(!memcmp(&decoded, &untouched, sizeof(decoded)));
}


static void roles_and_ambiguity(void)
{
    const char *const names[] = {"",
                                 ".debug_types",
                                 ".debug_info",
                                 ".debug_abbrev",
                                 ".debug_str",
                                 ".debug_line_str",
                                 ".debug_str_offsets",
                                 ".debug_line",
                                 ".unrelated_long_section_name"};
    Fixture_t         fixture;
    prepare(&fixture, names, sizeof(names) / sizeof(*names));
    TbSymbolCatalogPlan_t *plan =
        tb_symbol_catalog_plan_create(fixture.directory, fixture.descriptor, &fixture.account);
    CHECK(plan && finish(plan) == TB_SYMBOL_SUCCESS);
    TbSymbolCatalogRecipe_t recipe;
    CHECK(tb_symbol_catalog_plan_view(plan, &recipe));
    CHECK(!recipe.limitations && recipe.selection_count == 2 && recipe.association_count == 2);
    CHECK(recipe.selections[0].section_index == 1 && recipe.selections[0].kind == TB_SYMBOL_DWARF_TYPES);
    CHECK(recipe.selections[1].section_index == 2 && recipe.selections[0].abbrev_section == 3);
    CHECK(recipe.associations[0].source_scope == 0 && recipe.associations[0].info_scope == 1);
    CHECK(recipe.associations[1].source_scope == 1 && recipe.associations[1].info_scope == 1);
    CHECK(recipe.string_section == 4 && recipe.line_string_section == 5 && recipe.offset_section == 6);
    CHECK(recipe.line_section == 7 && tb_symbol_catalog_plan_progress(plan));
    round_trip(&recipe);
    recipe.associations[1].info_scope = 0;
    CHECK(!tb_symbol_catalog_recipe_bytes(&recipe));
    tb_symbol_catalog_plan_destroy(plan);
    cleanup(&fixture);

    const char *const conflicts[] = {".debug_info",   ".debug_info",   ".debug_types",
                                     ".debug_abbrev", ".debug_abbrev", ".debug_str",
                                     ".debug_str",    ".zdebug_line",  ".debug_line"};
    prepare(&fixture, conflicts, sizeof(conflicts) / sizeof(*conflicts));
    fixture.entries[8].header.flags = SHF_COMPRESSED;
    plan = tb_symbol_catalog_plan_create(fixture.directory, fixture.descriptor, &fixture.account);
    CHECK(plan && finish(plan) == TB_SYMBOL_SUCCESS && tb_symbol_catalog_plan_view(plan, &recipe));
    CHECK(recipe.limitations == (TB_SYMBOL_CATALOG_ROLE_CONFLICT | TB_SYMBOL_CATALOG_COMPRESSED |
                                 TB_SYMBOL_CATALOG_MISSING_ABBREVIATION));
    CHECK(recipe.selection_count == 3 && recipe.association_count == 2);
    CHECK(recipe.selections[0].abbrev_section == UINT64_MAX && recipe.string_section == UINT64_MAX);
    CHECK(recipe.associations[0].info_scope == 0 && recipe.associations[1].info_scope == 1);
    round_trip(&recipe);
    recipe.associations[0].info_scope = 1;
    CHECK(!tb_symbol_catalog_recipe_bytes(&recipe));
    tb_symbol_catalog_plan_destroy(plan);
    cleanup(&fixture);
}


static void limits_and_retirement(void)
{
    const char *names[65];
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        names[i] = ".debug_info";
    Fixture_t fixture;
    prepare(&fixture, names, 65);
    TbSymbolCatalogPlan_t *plan =
        tb_symbol_catalog_plan_create(fixture.directory, fixture.descriptor, &fixture.account);
    TbSymbolCatalogRecipe_t recipe;
    CHECK(plan && !tb_symbol_catalog_plan_view(plan, &recipe));
    CHECK(finish(plan) == TB_SYMBOL_RESOURCE_FAILURE && !tb_symbol_catalog_plan_view(plan, &recipe));
    tb_symbol_catalog_plan_destroy(plan);
    CHECK(!fixture.account.used);

    fixture.directory.count = 64;
    plan = tb_symbol_catalog_plan_create(fixture.directory, fixture.descriptor, &fixture.account);
    CHECK(plan && finish(plan) == TB_SYMBOL_SUCCESS && tb_symbol_catalog_plan_view(plan, &recipe));
    CHECK(recipe.selection_count == 64 && recipe.association_count == 64);
    round_trip(&recipe);
    tb_symbol_catalog_plan_destroy(plan);

    plan = tb_symbol_catalog_plan_create(fixture.directory, fixture.descriptor, &fixture.account);
    CHECK(plan && tb_symbol_catalog_plan_step(plan, 64) == TB_SYMBOL_PENDING);
    tb_symbol_catalog_plan_destroy(plan);
    CHECK(!fixture.account.used);
    fixture.directory.names = TB_SYMBOL_SECTION_NAMES_COMPRESSED;
    plan                    = tb_symbol_catalog_plan_create(fixture.directory, -1, &fixture.account);
    CHECK(plan && finish(plan) == TB_SYMBOL_SUCCESS && tb_symbol_catalog_plan_view(plan, &recipe));
    CHECK(recipe.limitations == TB_SYMBOL_CATALOG_NAMES_UNEXAMINED && !recipe.selection_count);
    round_trip(&recipe);
    tb_symbol_catalog_plan_destroy(plan);
    fixture.account.limit = 1;
    CHECK(!tb_symbol_catalog_plan_create(fixture.directory, fixture.descriptor, &fixture.account));
    cleanup(&fixture);
}


int main(void)
{
    roles_and_ambiguity();
    limits_and_retirement();
    puts("native catalog planning: PASS");

    return 0;
}
