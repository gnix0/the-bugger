#include "symbol/native_maps.h"

#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(1); \
    } \
} while (0)

static void records(void)
{
    const char file[] = "00400000-00452000 r-xp 00000000 08:02 173521 /path with spaces (deleted)\n";
    TbSymbolNativeMap_t map = {0};
    CHECK(tb_symbol_native_map_decode(file, sizeof(file) - 1, &map));
    CHECK(map.begin == 0x400000 && map.end == 0x452000 && map.offset == 0);
    CHECK(map.device_major == 8 && map.device_minor == 2 && map.inode == 173521);
    CHECK(map.readable && !map.writable && map.executable && !map.shared);

    const char anonymous[] = "00652000-00655000 rw-p 00000000 00:00 0\n";
    CHECK(tb_symbol_native_map_decode(anonymous, sizeof(anonymous) - 1, &map));
    CHECK(map.inode == 0 && map.readable && map.writable && !map.executable);

    const char maximum[] =
        "fffffffffffffffe-ffffffffffffffff ---s ffffffffffffffff ff:ff 18446744073709551615\n";
    CHECK(tb_symbol_native_map_decode(maximum, sizeof(maximum) - 1, &map));
    CHECK(map.begin == UINT64_MAX - 1 && map.end == UINT64_MAX && map.offset == UINT64_MAX);
    CHECK(map.inode == UINT64_MAX && map.shared && !map.readable);

    char boundary[TB_SYMBOL_NATIVE_MAP_LINE + 1];
    const char prefix[] = "1-2 r--p 0 00:00 0 ";
    memset(boundary, 'x', sizeof(boundary));
    memcpy(boundary, prefix, sizeof(prefix) - 1);
    boundary[TB_SYMBOL_NATIVE_MAP_LINE - 1] = '\n';
    CHECK(tb_symbol_native_map_decode(boundary, TB_SYMBOL_NATIVE_MAP_LINE, &map));
    boundary[TB_SYMBOL_NATIVE_MAP_LINE - 1] = 'x';
    boundary[TB_SYMBOL_NATIVE_MAP_LINE] = '\n';
    CHECK(!tb_symbol_native_map_decode(boundary, sizeof(boundary), &map));
}


static void rejection(void)
{
    static const char *const invalid[] = {
        "", "1-2 r--p 0 00:00 0", "2-2 r--p 0 00:00 0\n", "3-2 r--p 0 00:00 0\n",
        "10000000000000000-2 r--p 0 00:00 0\n", "1-2 rwxp 10000000000000000 00:00 0\n",
        "1-2 r--p 0 00:00 18446744073709551616\n", "1-2 r--p 0 00:00 -1\n",
        "1-2 r--p 0 00:00 1bad\n", "1-2 r--p 0 00:00 \n", "1-2 r--p 0 00: 0\n",
        "1-2 r--p 0 :00 0\n", "1-2 r--p 0 00:00 +1\n", "1-2 r--q 0 00:00 0\n",
        "1-2 abcp 0 00:00 0\n", "1-2 r--p0 00:00 0\n", "1-2 r--p 0 00:00 0\nextra\n"
    };
    TbSymbolNativeMap_t expected = {
        .begin = 5,
        .end   = 9,
        .inode = 12
    };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        TbSymbolNativeMap_t candidate = expected;
        CHECK(!tb_symbol_native_map_decode(invalid[i], strlen(invalid[i]), &candidate));
        CHECK(candidate.begin == expected.begin && candidate.end == expected.end &&
              candidate.inode == expected.inode);
    }

    const char embedded[] = "1-2 r--p 0 00:00 0 a\0b\n";
    TbSymbolNativeMap_t candidate = expected;
    CHECK(!tb_symbol_native_map_decode(embedded, sizeof(embedded) - 1, &candidate));
    CHECK(!tb_symbol_native_map_decode(NULL, 1, &candidate));
    CHECK(!tb_symbol_native_map_decode("\n", 1, NULL));
}


static void inventories(void)
{
    TbSymbolNativeMap_t entries[TB_SYMBOL_NATIVE_MAPS];
    for (size_t i = 0; i < TB_SYMBOL_NATIVE_MAPS; ++i) {
        entries[i] = (TbSymbolNativeMap_t) {
            .begin = i * 2,
            .end   = i * 2 + 2
        };
    }
    TbSymbolNativeMaps_t maps = {
        .entries = entries,
        .count   = TB_SYMBOL_NATIVE_MAPS
    };
    CHECK(tb_symbol_native_maps_valid(maps));
    maps.count = TB_SYMBOL_NATIVE_MAPS + 1;
    CHECK(!tb_symbol_native_maps_valid(maps));
    maps.count = 0;
    CHECK(!tb_symbol_native_maps_valid(maps));
    maps.count = 2;
    entries[1].begin = 1;
    CHECK(!tb_symbol_native_maps_valid(maps));
    entries[1].begin = 2;
    entries[1].end = 2;
    CHECK(!tb_symbol_native_maps_valid(maps));
    maps.entries = NULL;
    CHECK(!tb_symbol_native_maps_valid(maps));
}


static TbSymbolNativeLoadStatus_e run_load(TbSymbolNativeLoadRequest_t request, size_t slice)
{
    TbSymbolNativeLoad_t load;
    TbSymbolNativeLoadStatus_e status = tb_symbol_native_load_init(&load, request);
    unsigned steps = 0;
    while (status == TB_SYMBOL_NATIVE_LOAD_PENDING) {
        status = tb_symbol_native_load_step(&load, slice);
        CHECK(++steps < 10000);
    }
    return status;
}


static void load_mapping(void)
{
    TbSymbolNativeMap_t maps[] = {
        {
            .begin        = 0x55555000,
            .end          = 0x55556000,
            .device_major = 8,
            .device_minor = 2,
            .inode        = 42,
            .readable     = true
        },
        {
            .begin        = 0x55556000,
            .end          = 0x55558000,
            .offset       = 0x1000,
            .device_major = 8,
            .device_minor = 2,
            .inode        = 42,
            .readable     = true,
            .writable     = true
        },
        {
            .begin    = 0x55558000,
            .end      = 0x5555a000,
            .readable = true,
            .writable = true
        }
    };
    TbSymbolNativeLoadRequest_t request = {
        .maps = {
            .entries = maps,
            .count   = sizeof(maps) / sizeof(*maps)
        },
        .file = {
            .device_major = 8,
            .device_minor = 2,
            .inode        = 42
        },
        .program = {
            .type            = PT_LOAD,
            .virtual_address = 0x400000,
            .file_bytes      = 0x2100,
            .memory_bytes    = 0x5000
        },
        .runtime_begin = 0x55555000,
        .page_bytes    = 4096
    };
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_COMPLETE);
    CHECK(run_load(request, 256) == TB_SYMBOL_NATIVE_LOAD_COMPLETE);

    maps[1].inode = 43;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[1].inode = 42;
    maps[1].device_minor = 3;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[1].device_minor = 2;
    maps[1].offset = 0x2000;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[1].offset = 0x1000;
    maps[1].begin += 0x1000;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[1].begin -= 0x1000;
    maps[1].shared = true;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[1].shared = false;
    maps[1].inode = 0;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[1].inode = 42;
    maps[2].inode = 42;
    maps[2].device_major = 8;
    maps[2].device_minor = 2;
    maps[2].offset = 0x3000;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED);
    maps[2].inode = 0;
    maps[2].device_major = 0;
    maps[2].device_minor = 0;
    maps[2].offset = 0;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_COMPLETE);

    request.page_bytes = 3;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_INVALID);
    request.page_bytes = 4096;
    request.program.offset = 1;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_INVALID);
    request.program.offset = 0;
    request.runtime_begin = UINT64_MAX - 4095;
    CHECK(run_load(request, 1) == TB_SYMBOL_NATIVE_LOAD_INVALID);
}


int main(void)
{
    records();
    rejection();
    inventories();
    load_mapping();
    puts("PASS bounded native mappings, complete inventory shape and exact PT_LOAD reconciliation");
    return 0;
}
