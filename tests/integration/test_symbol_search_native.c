#define _POSIX_C_SOURCE 200809L /* NOLINT(bugprone-reserved-identifier) -- Frozen fixture reads. */
#include "symbol/search.h"
#include "symbol/symbols.h"
#include "symbol/elf_catalog.h"
#include "symbol/window.h"
#include "../support/check.h"

#include <fcntl.h>
#include <gelf.h>
#include <libelf.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    CHECK(argc == 2 && elf_version(EV_CURRENT) != EV_NONE);
    char path[] = "/tmp/tb-search-native-XXXXXX";
    int writer = mkstemp(path);
    int input = open(argv[1], O_RDONLY | O_CLOEXEC);
    CHECK(writer >= 0 && input >= 0);
    unsigned char bytes[4096];
    ssize_t read_bytes;
    while ((read_bytes = read(input, bytes, sizeof(bytes))) > 0)
        CHECK(write(writer, bytes, (size_t)read_bytes) == read_bytes);
    CHECK(read_bytes == 0 && close(input) == 0 && fchmod(writer, 0400) == 0 && close(writer) == 0);
    int descriptor = open(path, O_RDONLY | O_CLOEXEC);
    struct stat info;
    CHECK(descriptor >= 0 && fstat(descriptor, &info) == 0 && info.st_size > 0);
    TbSymbolStorageInfo_t backing = {
        .key = {
            .device = (uint64_t)info.st_dev,
            .inode  = (uint64_t)info.st_ino
        },
        .bytes = (uint64_t)info.st_size
    };
    TbSymbolBudget_t decoder;
    TbSymbolBudget_t index_account;
    TbSymbolBudget_t query_account;
    CHECK(tb_symbol_budget_init(&decoder, 2 * 1024 * 1024));
    CHECK(tb_symbol_budget_init(&index_account, 1024 * 1024));
    CHECK(tb_symbol_budget_init(&query_account, 1024 * 1024));
    TbSymbolSections_t *sections = tb_symbol_sections_create(backing, descriptor, &decoder);
    CHECK(sections);
    TbSymbolOutcome_e outcome = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; turn < 100000 && outcome == TB_SYMBOL_PENDING; ++turn)
        outcome = tb_symbol_sections_step(sections, 257);
    TbSymbolSectionsView_t directory;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_sections_view(sections, &directory));
    Elf *reference = elf_begin(descriptor, ELF_C_READ, NULL);
    CHECK(reference);

    /* Explicit fixture capacities, not production index/name sizing defaults. */
    TbSymbolIndexRecord_t records[512];
    unsigned char names[512][256];
    size_t count = 0;
    unsigned tables = 0;
    unsigned main_counts[2] = {0};
    size_t raw_entries = 0;
    for (uint64_t table = 0; table < directory.count; ++table) {
        uint32_t type = directory.entries[table].header.type;
        if (type != SHT_SYMTAB && type != SHT_DYNSYM)
            continue;
        TbSymbolSymbols_t *symbols = tb_symbol_symbols_create(directory, (TbSymbolTableSelection_t) {
            .section_index = table,
            .descriptor    = descriptor
        }, &decoder);
        CHECK(symbols);
        outcome = TB_SYMBOL_PENDING;
        for (unsigned turn = 0; turn < 100000 && outcome == TB_SYMBOL_PENDING; ++turn)
            outcome = tb_symbol_symbols_step(symbols, 257);
        TbSymbolSymbolsView_t inventory;
        CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_symbols_view(symbols, &inventory));
        raw_entries += (size_t)inventory.count;
        Elf_Data *reference_data = elf_getdata(elf_getscn(reference, (size_t)table), NULL);
        CHECK(reference_data);
        for (uint64_t entry = 0; entry < inventory.count; ++entry) {
            const TbSymbolElfEntry_t *source = &inventory.entries[entry];
            unsigned kind = ELF64_ST_TYPE(source->raw.info);
            if (!source->has_name || source->reference != TB_SYMBOL_ELF_REF_ORDINARY ||
                (kind != STT_FUNC && kind != STT_OBJECT && kind != STT_TLS)) {
                continue;
            }
            CHECK(count < 512 && source->name_bytes < sizeof(names[count]));
            CHECK(pread(descriptor, names[count], (size_t)source->name_bytes + 1,
                  (off_t)source->name_offset) == (ssize_t)source->name_bytes + 1);
            CHECK(!names[count][source->name_bytes]);
            GElf_Sym expected;
            CHECK(gelf_getsym(reference_data, (int)entry, &expected));
            const char *name = elf_strptr(reference, directory.entries[table].header.link, expected.st_name);
            CHECK(name && strlen(name) == source->name_bytes &&
                  memcmp(name, names[count], (size_t)source->name_bytes) == 0);
            records[count] = (TbSymbolIndexRecord_t) {
                .identity = {
                    .content_id    = 1,
                    .kind          = inventory.kind,
                    .section_index = table,
                    .record_offset = source->record_offset
                },
                .kind = kind == STT_FUNC ? TB_SYMBOL_ENTITY_FUNCTION : TB_SYMBOL_ENTITY_DATA,
                .role = TB_SYMBOL_ROLE_DEFINITION,
                .fields = {
                    [TB_SYMBOL_INDEX_NAME] = {
                        .text = {
                            .data  = names[count],
                            .bytes = (size_t)source->name_bytes
                        },
                        .available = true
                    }
                }
            };
            if (strcmp(name, "main") == 0)
                ++main_counts[type == SHT_DYNSYM];
            ++count;
        }
        ++tables;
        tb_symbol_symbols_destroy(symbols);
    }
    CHECK(tables == 2 && count && main_counts[0] == 1 && main_counts[1] == 1);
    TbSymbolIndex_t *index = tb_symbol_index_create((TbSymbolIndexRequest_t) {
        .capture = {
            .context          = 1,
            .revision         = 1,
            .content          = 1,
            .content_revision = 1,
            .slot             = 1,
            .backing          = backing
        },
        .origin = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .origin_path = {
            .data  = (const unsigned char *)argv[1],
            .bytes = strlen(argv[1])
        },
        .records      = records,
        .count        = count,
        .record_limit = 512
    }, &index_account);
    CHECK(index);
    outcome = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; turn < 100000 && outcome == TB_SYMBOL_PENDING; ++turn)
        outcome = tb_symbol_index_step(index, 64);
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_index_count(index) == count);

    size_t decoder_before = decoder.used;
    TbSymbolElfCatalog_t *catalog = tb_symbol_elf_catalog_create((TbSymbolElfCatalogRequest_t) {
        .capture = {
            .context          = 1,
            .revision         = 1,
            .content          = 1,
            .content_revision = 1,
            .slot             = 1,
            .backing          = backing
        },
        .directory   = directory,
        .origin      = TB_SYMBOL_COMPANION_ORIGIN_PRIMARY,
        .origin_path = {
            .data  = (const unsigned char *)argv[1],
            .bytes = strlen(argv[1])
        },
        .descriptor  = descriptor,
        .provenance  = 6,
        .entry_limit = raw_entries
    }, (TbSymbolElfCatalogBudgets_t) {
        .construction = &decoder,
        .index        = &index_account
    });
    CHECK(catalog);
    outcome = TB_SYMBOL_PENDING;
    for (unsigned turn = 0; turn < 100000 && outcome == TB_SYMBOL_PENDING; ++turn)
        outcome = tb_symbol_elf_catalog_step(catalog, 257);
    TbSymbolElfCatalogCoverage_t coverage;
    CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_elf_catalog_coverage(catalog, &coverage));
    CHECK(coverage.selected_tables == 2 && coverage.validated_tables == 2 &&
          coverage.unsupported_tables == 0 && coverage.raw_entries == raw_entries &&
          coverage.definitions == count);
    TbSymbolIndex_t *native_index = tb_symbol_elf_catalog_take_index(catalog);
    CHECK(native_index && tb_symbol_index_count(native_index) == count);
    CHECK(!tb_symbol_elf_catalog_take_index(catalog));
    tb_symbol_elf_catalog_destroy(catalog);
    CHECK(decoder.used == decoder_before);
    for (size_t i = 0; i < count; ++i) {
        TbSymbolIndexRecord_t expected;
        TbSymbolIndexRecord_t actual;
        CHECK(tb_symbol_index_record(index, i, &expected) &&
              tb_symbol_index_record(native_index, i, &actual));
        CHECK(tb_symbol_record_equal(&expected.identity, &actual.identity));
        CHECK(actual.kind == expected.kind && actual.role == expected.role);
        CHECK(!actual.fields[TB_SYMBOL_INDEX_NAME].available &&
              !actual.fields[TB_SYMBOL_INDEX_QUALIFIED].available &&
              !actual.fields[TB_SYMBOL_INDEX_SOURCE_PATH].available);
        CHECK(actual.fields[TB_SYMBOL_INDEX_LINKAGE].available &&
              actual.fields[TB_SYMBOL_INDEX_LINKAGE].text.bytes ==
                  expected.fields[TB_SYMBOL_INDEX_NAME].text.bytes);
        CHECK(memcmp(actual.fields[TB_SYMBOL_INDEX_LINKAGE].text.data,
                     expected.fields[TB_SYMBOL_INDEX_NAME].text.data,
                     expected.fields[TB_SYMBOL_INDEX_NAME].text.bytes) == 0);
    }
    memset(names, 0, sizeof(names));
    memset(records, 0, sizeof(records));
    TbSymbolPattern_t *pattern = tb_symbol_pattern_create((TbSymbolPatternRequest_t) {
        .text = {
            .data  = (const unsigned char *)"main",
            .bytes = 4
        },
        .mode = TB_SYMBOL_MATCH_EXACT
    }, &query_account);
    CHECK(pattern);
    while (tb_symbol_pattern_step(pattern, 1) == TB_SYMBOL_PENDING) {
    }
    CHECK(tb_symbol_pattern_ready(pattern));
    for (unsigned mode = 0; mode < 3; ++mode) {
        TbSymbolSearchRequest_t request;
        tb_symbol_search_defaults(&request);
        request.name = pattern;
        if (mode)
            request.provenance = mode == 1 ? TB_SYMBOL_SEARCH_SYMTAB :
                                            TB_SYMBOL_SEARCH_SYMTAB | TB_SYMBOL_SEARCH_DYNSYM;
        TbSymbolSearch_t *query = tb_symbol_search_create(index, request, &query_account);
        CHECK(query);
        outcome = TB_SYMBOL_PENDING;
        while (outcome == TB_SYMBOL_PENDING)
            outcome = tb_symbol_search_step(query, 17);
        CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_search_count(query) == mode);
        TbSymbolRecordKind_e provenance = TB_SYMBOL_RECORD_INVALID;
        for (unsigned ordinal = 0; ordinal < mode; ++ordinal) {
            TbSymbolSearchHit_t hit;
            TbSymbolIndexRecord_t result;
            CHECK(tb_symbol_search_hit(query, ordinal, &hit) && hit.matched_fields == TB_SYMBOL_SEARCH_NAME);
            CHECK(tb_symbol_index_record(index, hit.ordinal, &result));
            CHECK(result.kind == TB_SYMBOL_ENTITY_FUNCTION && result.identity.kind != provenance);
            CHECK(result.fields[TB_SYMBOL_INDEX_NAME].text.bytes == 4);
            provenance = result.identity.kind;
        }
        tb_symbol_search_destroy(query);

        query = tb_symbol_search_create(native_index, request, &query_account);
        CHECK(query);
        outcome = TB_SYMBOL_PENDING;
        while (outcome == TB_SYMBOL_PENDING)
            outcome = tb_symbol_search_step(query, 17);
        CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_search_count(query) == mode);
        TbSymbolWindow_t *window = tb_symbol_window_build(query, (TbSymbolWorkIdentity_t) {
            .request    = 1,
            .consumer   = 2,
            .revision   = 3,
            .generation = 4
        }, 0, &query_account);
        CHECK(window);
        outcome = TB_SYMBOL_PENDING;
        while (outcome == TB_SYMBOL_PENDING)
            outcome = tb_symbol_window_step(window);
        TbSymbolWindowView_t view;
        CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_window_view(window, &view) &&
              view.cursor.total == mode && view.cursor.capture.content == 1);
        for (unsigned i = 0; i < mode; ++i) {
            TbSymbolWindowRow_t row;
            CHECK(tb_symbol_window_row(window, i, &row) && row.matched_fields == TB_SYMBOL_SEARCH_LINKAGE);
            CHECK(row.fields[TB_SYMBOL_INDEX_LINKAGE].text.bytes == 4 &&
                  memcmp(row.fields[TB_SYMBOL_INDEX_LINKAGE].text.data, "main", 4) == 0);
        }
        tb_symbol_search_destroy(query);
        TbSymbolMatchText_t payload;
        CHECK(tb_symbol_window_payload(window, &payload));
        TbSymbolWindow_t *decoded = tb_symbol_window_decode(payload.data, payload.bytes, &query_account);
        CHECK(decoded);
        outcome = TB_SYMBOL_PENDING;
        while (outcome == TB_SYMBOL_PENDING)
            outcome = tb_symbol_window_step(decoded);
        CHECK(outcome == TB_SYMBOL_SUCCESS && tb_symbol_window_view(decoded, &view) &&
              view.cursor.total == mode);
        tb_symbol_window_destroy(decoded);
        tb_symbol_window_destroy(window);
    }
    tb_symbol_pattern_destroy(pattern);
    tb_symbol_index_destroy(index);
    tb_symbol_index_destroy(native_index);
    CHECK(!index_account.used && !query_account.used);
    CHECK(elf_end(reference) == 0);
    tb_symbol_sections_destroy(sections);
    CHECK(!decoder.used && close(descriptor) == 0 && unlink(path) == 0);
    printf("PASS native ELF tables, independent name comparison and physical discovery: %zu records\n",
           count);
    return 0;
}
