#include "session/setup.h"
#include "../support/check.h"

#include <stdlib.h>
#include <string.h>

static TbSetup_t *setup(void)
{
    TbSetup_t *value = calloc(1, sizeof(*value));
    CHECK(value);
    value->next_id = 7;
    value->columns[0] = 3600;
    value->columns[1] = 3400;
    value->columns[2] = 3000;
    value->row_ratio = 6200;
    for (int i = 0; i < 6; ++i) {
        value->roots[i] = i;
        value->nodes[i] = (TbSetupNode_t) {
            .used   = true,
            .pane   = i,
            .first  = -1,
            .second = -1
        };
        value->panes[i] = (TbSetupPane_t) {
            .used         = true,
            .id           = (uint64_t)i + 1,
            .tab_count    = 1,
            .memory_bytes = 128,
            .memory_group = 1
        };
    }
    CHECK(tb_setup_valid(value));
    return value;
}


static TbSetupNative_t selection(TbSetupNativeKind_e kind)
{
    TbSetupNative_t value = {
        .id             = 7,
        .kind           = kind,
        .label          = "duplicate name",
        .artifact_bytes = 128,
        .origin         = "/recorded/build with spaces/program.elf",
        .record = {
            .kind    = 1,
            .section = UINT64_MAX,
            .unit    = 16,
            .offset  = 32
        },
        .location = {
            .kind    = 2,
            .section = UINT64_MAX,
            .address = UINT64_MAX,
            .bytes   = 4
        }
    };
    memset(value.digest, 'a', 64);
    value.digest[64] = 0;
    if (kind == TB_SETUP_NATIVE_MEMORY)
        value.pane = 4;
    if (kind == TB_SETUP_NATIVE_BREAKPOINT) {
        value.group = 7;
        value.ignore = 5;
        value.hardware = true;
        value.location.kind = 1;
    }
    if (kind == TB_SETUP_NATIVE_SOURCE) {
        value.pane = 1;
        value.source = value.record;
        value.location.kind = 0;
        value.location.line = 9;
        value.location.derivation = 3;
        memcpy(value.location.path, "/compiled/source.c", sizeof("/compiled/source.c"));
        memcpy(value.local_path, "/local/source.c", sizeof("/local/source.c"));
    }
    CHECK(tb_setup_native_valid(&value));
    return value;
}


static void roundtrips(void)
{
    TbSetup_t *value = setup();
    json_object *encoded = tb_setup_encode(value);
    CHECK(encoded && json_object_object_length(encoded) == 8);
    TbSetup_t *legacy = tb_setup_decode(encoded);
    CHECK(legacy && !legacy->native_count && tb_setup_equal(value, legacy));
    json_object_put(encoded);
    free(legacy);

    for (int kind = TB_SETUP_NATIVE_WATCH; kind <= TB_SETUP_NATIVE_BREAKPOINT; ++kind) {
        value->native_count = 1;
        value->next_id = 8;
        value->native[0] = selection((TbSetupNativeKind_e)kind);
        encoded = tb_setup_encode(value);
        CHECK(encoded && json_object_object_length(encoded) == 9);
        TbSetup_t *decoded = tb_setup_decode(encoded);
        CHECK(decoded && tb_setup_equal(value, decoded));
        CHECK(decoded->native[0].location.address == UINT64_MAX);
        CHECK(!strcmp(decoded->native[0].digest, value->native[0].digest));
        free(decoded);
        json_object_put(encoded);
    }

    value->native_count = TB_SETUP_NATIVE;
    value->next_id = TB_SETUP_NATIVE + 7;
    for (size_t i = 0; i < TB_SETUP_NATIVE; ++i) {
        value->native[i] = selection(TB_SETUP_NATIVE_WATCH);
        value->native[i].id = i + 7;
        value->native[i].record.offset = i;
    }
    encoded = tb_setup_encode(value);
    CHECK(encoded);
    TbSetup_t *decoded = tb_setup_decode(encoded);
    CHECK(decoded && tb_setup_equal(value, decoded));
    free(decoded);
    json_object_put(encoded);
    value->native_count = TB_SETUP_NATIVE + 1;
    CHECK(!tb_setup_encode(value));
    free(value);
}


static void malformed(void)
{
    TbSetup_t *value = setup();
    value->native_count = 1;
    value->next_id = 8;
    value->native[0] = selection(TB_SETUP_NATIVE_WATCH);
    json_object *encoded = tb_setup_encode(value);
    json_object *native;
    CHECK(json_object_object_get_ex(encoded, "native", &native));
    CHECK(!json_object_object_add(native, "version", json_object_new_int(2)));
    CHECK(!tb_setup_decode(encoded));
    CHECK(!json_object_object_add(native, "version", json_object_new_int(1)));
    json_object *entries;
    CHECK(json_object_object_get_ex(native, "entries", &entries));
    json_object *entry = json_object_array_get_idx(entries, 0);
    CHECK(!json_object_object_add(entry, "runtime_address", json_object_new_int(4096)));
    CHECK(!tb_setup_decode(encoded));
    json_object_object_del(entry, "runtime_address");
    CHECK(!json_object_object_add(entry, "digest", json_object_new_string("unfinished")));
    CHECK(!tb_setup_decode(encoded));
    CHECK(!json_object_object_add(entry, "digest", json_object_new_string(value->native[0].digest)));
    json_object *record;
    CHECK(json_object_object_get_ex(entry, "record", &record));
    CHECK(!json_object_object_add(record, "offset", json_object_new_string("10000000000000000")));
    CHECK(!tb_setup_decode(encoded));
    CHECK(!json_object_object_add(record, "offset", json_object_new_string("0000000000000020")));
    CHECK(!json_object_object_add(entry, "label", json_object_new_string_len("a\0b", 3)));
    CHECK(!tb_setup_decode(encoded));
    json_object_put(encoded);

    value->native[0] = selection(TB_SETUP_NATIVE_BREAKPOINT);
    value->native[0].group = 99;
    CHECK(!tb_setup_valid(value));
    value->native[0].group = 7;
    value->native_count = 2;
    value->native[1] = value->native[0];
    CHECK(!tb_setup_valid(value));
    value->native[1].id = value->next_id++;
    CHECK(tb_setup_valid(value));
    value->native[1].record.kind = 4;
    CHECK(!tb_setup_valid(value));
    free(value);
}


int main(void)
{
    roundtrips();
    malformed();
    puts("PASS versioned inert native setup schema, legacy roundtrips, exact coordinates and strict failures");
    return EXIT_SUCCESS;
}
