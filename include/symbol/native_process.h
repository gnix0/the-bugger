#ifndef THE_BUGGER_SYMBOL_NATIVE_PROCESS_H
#define THE_BUGGER_SYMBOL_NATIVE_PROCESS_H

#include "symbol/native_maps.h"
#include "symbol/storage.h"

#include <sys/types.h>

typedef struct tb_symbol_native_process TbSymbolNativeProcess_t;

typedef struct {
    pid_t                    pid;
    TbSymbolNativeMaps_t      maps;
    TbSymbolStorageInfo_t     executable;
    int                      descriptor;
    uint64_t                 entry;
    uint64_t                 program_headers;
    uint64_t                 program_count;
    uint64_t                 page_bytes;
} TbSymbolNativeProcessView_t;

/* Helper-only bounded metadata acquisition for an explicitly selected local
 * Linux process. Construction performs no I/O. A pidfd pins process identity;
 * procfs supplies the actual executable, complete mappings and kernel auxv.
 * The executable descriptor is borrowed until destruction. No target bytes,
 * discovery, artifact admission, runtime binding or authorization is produced.
 * The caller must independently establish its stopped all-stop session context,
 * full retained-artifact correspondence, ABI and load/section reconciliation.
 * This initial acquisition profile decodes ELF64 little-endian auxiliary words;
 * other process ABIs must not use it. Executables require the existing qualified
 * local filesystem types and a non-release-candidate Linux kernel >= 6.13
 * with upstream executable write protection; older/unknown kernels and
 * remote/FUSE/unknown backing are unsupported. No global
 * memory-map browsing interface. */
TbSymbolNativeProcess_t *tb_symbol_native_process_create(pid_t pid, TbSymbolBudget_t *construction);
/* One filesystem action, bounded parse or at most 256 entry copies per step.
 * max_bytes 64..65536. The helper parent supervises blocked procfs/filesystem
 * calls independently. EINTR/EAGAIN do not count as meaningful progress. */
TbSymbolOutcome_e tb_symbol_native_process_step(TbSymbolNativeProcess_t *process, size_t max_bytes);
uint64_t tb_symbol_native_process_progress(const TbSymbolNativeProcess_t *process);
int tb_symbol_native_process_error(const TbSymbolNativeProcess_t *process);
bool tb_symbol_native_process_view(const TbSymbolNativeProcess_t *process, TbSymbolNativeProcessView_t *view);
/* Start another bounded executable-identity/liveness check after external
 * equality/ELF work. No I/O on admission. Maps are not rescanned: their separate
 * captured all-stop/context dependency must remain current throughout the job. */
bool tb_symbol_native_process_recheck(TbSymbolNativeProcess_t *process);
void tb_symbol_native_process_destroy(TbSymbolNativeProcess_t *process);

#endif // THE_BUGGER_SYMBOL_NATIVE_PROCESS_H
