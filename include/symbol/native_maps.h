#ifndef THE_BUGGER_SYMBOL_NATIVE_MAPS_H
#define THE_BUGGER_SYMBOL_NATIVE_MAPS_H

#include "symbol/elf.h"

enum {
    TB_SYMBOL_NATIVE_MAP_LINE = 8192,
    TB_SYMBOL_NATIVE_MAPS     = 4096
};

typedef struct {
    uint64_t begin;
    uint64_t end;
    uint64_t offset;
    uint64_t device_major;
    uint64_t device_minor;
    uint64_t inode;
    bool     readable;
    bool     writable;
    bool     executable;
    bool     shared;
} TbSymbolNativeMap_t;

/* Decode one complete Linux procfs maps record, including its newline. The
 * optional pathname is opaque: it never selects or reopens an artifact. Bounded,
 * allocation-free, no I/O; failure leaves output unchanged. Permissions and file
 * coordinates alone establish neither correspondence nor ordinary-memory access. */
bool tb_symbol_native_map_decode(const void *input, size_t bytes, TbSymbolNativeMap_t *map);

typedef struct {
    const TbSymbolNativeMap_t *entries;
    size_t                    count;
} TbSymbolNativeMaps_t;

/* Complete inventory shape only. The acquisition owner must independently
 * establish process identity, snapshot completion and current stopped context.
 * Empty, excessive, overlapping or out-of-order inventories are rejected. */
bool tb_symbol_native_maps_valid(TbSymbolNativeMaps_t maps);

typedef struct {
    uint64_t device_major;
    uint64_t device_minor;
    uint64_t inode;
} TbSymbolNativeFile_t;

typedef struct {
    TbSymbolNativeMaps_t maps;
    TbSymbolNativeFile_t file;
    TbSymbolElfProgram_t program;
    uint64_t             runtime_begin;
    uint64_t             page_bytes;
} TbSymbolNativeLoadRequest_t;

typedef enum {
    TB_SYMBOL_NATIVE_LOAD_PENDING,
    TB_SYMBOL_NATIVE_LOAD_COMPLETE,
    TB_SYMBOL_NATIVE_LOAD_INVALID,
    TB_SYMBOL_NATIVE_LOAD_UNSUPPORTED
} TbSymbolNativeLoadStatus_e;

typedef struct {
    TbSymbolNativeLoadRequest_t request;
    uint64_t                   cursor;
    uint64_t                   end;
    uint64_t                   file_end;
    uint64_t                   file_page_end;
    size_t                     mapping;
    uint64_t                   progress;
    TbSymbolNativeLoadStatus_e  status;
    bool                       initialized;
} TbSymbolNativeLoad_t;

/* Reconcile one complete PT_LOAD against a separately acquired ordered maps
 * inventory and an independently selected runtime start. Validate each segment
 * separately; this component neither selects a process nor infers a load bias.
 * File bytes must match exact device/inode/offset coordinates. Only private
 * mappings participate; full BSS pages require anonymous mappings, while the
 * final partial file page may supply the loader's zero-filled tail. No pathname,
 * mapping permission, BSS classification or successful reconciliation alone is
 * artifact correspondence or access permission. Borrow the complete inventory
 * unchanged; its acquisition owner validates all record/order boundaries. */
TbSymbolNativeLoadStatus_e tb_symbol_native_load_init(TbSymbolNativeLoad_t *load,
    TbSymbolNativeLoadRequest_t request);
/* At most 256 map/transition steps. Failure never reports a checked prefix as a
 * complete load. No allocation, filesystem access or target operation. */
TbSymbolNativeLoadStatus_e tb_symbol_native_load_step(TbSymbolNativeLoad_t *load, size_t max_steps);

#endif // THE_BUGGER_SYMBOL_NATIVE_MAPS_H
