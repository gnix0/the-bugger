#ifndef THE_BUGGER_SYMBOL_NATIVE_IMAGE_H
#define THE_BUGGER_SYMBOL_NATIVE_IMAGE_H

#include "symbol/native_process.h"
#include "symbol/sections.h"
#include "symbol/runtime_images.h"

enum {
    TB_SYMBOL_NATIVE_PROGRAMS = 1024,
    TB_SYMBOL_NATIVE_IMAGE_RECEIPT = 96,
    TB_SYMBOL_NATIVE_INVENTORY_HEADER = 16
};

typedef struct tb_symbol_native_image TbSymbolNativeImage_t;

typedef struct {
    TbSymbolRuntimeContext_t current;
    pid_t                    pid;
    TbGdbGuardState_e         qualification;
} TbSymbolNativeContext_t;

/* Frontend metadata only, including the independent process qualification.
 * Stopped operations require stopped=true; installation ownership can inspect
 * the same process epoch while running without acquiring access permission. */
typedef bool (*tb_symbol_native_context_fn)(void *user, TbSymbolNativeContext_t *context);

typedef struct {
    TbSymbolSectionsView_t directory;
    uint64_t              section;
    int                   descriptor;
    pid_t                 pid;
} TbSymbolNativeImageRequest_t;

typedef struct {
    TbSymbolStorageInfo_t executable;
    uint64_t             section;
    uint64_t             artifact_begin;
    uint64_t             runtime_begin;
    uint64_t             bytes;
    uint64_t             entry;
    pid_t                pid;
    bool                 readable;
    bool                 writable;
    bool                 executable_mapping;
    bool                 executable_section;
} TbSymbolNativeImageView_t;

/* Helper-side Linux x86-64 main-executable profile. Borrows the complete frozen
 * directory/descriptor and enclosing stopped session capture. Full executable
 * comparison, kernel main-image auxv and every PT_LOAD mapping are independent
 * checks. The process must remain in its captured all-stop context; the frontend
 * rechecks that dependency before publication/dispatch. This is not a DSO or
 * general filesystem profile: it requires Linux executable write denial for the
 * actual /proc/PID/exe file throughout comparison, not timestamp-based coherence.
 * remote-target profile and does not authorize access or establish scalar ABI.
 * Constructor performs no I/O; all arrays/children use the required account. */
TbSymbolNativeImage_t *tb_symbol_native_image_create(TbSymbolNativeImageRequest_t request,
    TbSymbolBudget_t *construction);
TbSymbolOutcome_e tb_symbol_native_image_step(TbSymbolNativeImage_t *image, size_t max_bytes);
uint64_t tb_symbol_native_image_progress(const TbSymbolNativeImage_t *image);
int tb_symbol_native_image_error(const TbSymbolNativeImage_t *image);
/* Positive frozen-input integrity failure, separate from a changed live process
 * or unsupported mapping. Only this dependency loss invalidates retained bytes. */
bool tb_symbol_native_image_backing_changed(const TbSymbolNativeImage_t *image);
bool tb_symbol_native_image_view(const TbSymbolNativeImage_t *image, TbSymbolNativeImageView_t *view);
/* Complete supported allocated-storage inventory, in physical section order.
 * No prefix on unsupported relationships, cancellation or capacity exhaustion. */
size_t tb_symbol_native_image_count(const TbSymbolNativeImage_t *image);
bool tb_symbol_native_image_at(const TbSymbolNativeImage_t *image, size_t ordinal,
    TbSymbolNativeImageView_t *view);
void tb_symbol_native_image_destroy(TbSymbolNativeImage_t *image);
/* Complete private versioned wire shape, no pointers or descriptor transfer.
 * Decoding does not establish proof provenance; the frontend must match the
 * captured operation, artifact lease, PID, section and current session stamp. */
bool tb_symbol_native_image_encode(TbSymbolNativeImageView_t view, void *output, size_t bytes);
bool tb_symbol_native_image_decode(const void *input, size_t bytes, TbSymbolNativeImageView_t *view);

typedef struct {
    TbSymbolNativeImageView_t *entries;
    size_t                    capacity;
    size_t                    count;
} TbSymbolNativeImageInventory_t;

/* Full immutable TBNR v1 payload: header/count then ordered TBNI receipts.
 * All rows must refer to one exact PID/executable/entry. Validate the complete
 * payload before writing caller-owned candidate storage or count. Input/output
 * do not overlap; the caller publishes only its accepted complete candidate. */
bool tb_symbol_native_inventory_decode(const void *input, size_t bytes,
    TbSymbolNativeImageInventory_t *inventory);

#endif // THE_BUGGER_SYMBOL_NATIVE_IMAGE_H
