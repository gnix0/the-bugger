#ifndef THE_BUGGER_SYMBOL_NATIVE_PROFILES_H
#define THE_BUGGER_SYMBOL_NATIVE_PROFILES_H

#include "symbol/native_image.h"

typedef struct tb_symbol_native_profiles TbSymbolNativeProfiles_t;

typedef struct {
    TbSymbolArtifacts_t        *artifacts;
    TbSymbolRuntimeImages_t    *images;
    TbSymbolBudget_t           *prepared;
    TbSymbolBudget_t           *construction;
    uint64_t                   *identities;
    tb_symbol_native_context_fn current;
    void                       *user;
} TbSymbolNativeProfilesConfig_t;

typedef struct {
    TbSymbolArtifactCapture_t      capture;
    TbSymbolNativeContext_t        context;
    TbSymbolNativeImageInventory_t inventory;
} TbSymbolNativeProfileCandidate_t;

typedef struct {
    TbSymbolRuntimeImages_t   *images;
    TbSymbolRuntimeBinding_t   binding;
    TbSymbolRuntimeContext_t   current;
    TbSymbolNativeImageView_t  section;
    uint64_t                  representation;
} TbSymbolNativeResolved_t;

/* Frontend proof ownership for the qualified local main-image producer. Not a
 * generic way to turn mapping shapes into claims. Import only a complete genuine
 * NATIVE_IMAGE result after exact work/generation/lease validation and helper
 * retirement; the candidate's captured session must still agree. Callback owners
 * and this manager outlive every queued consumer/guard borrowing them. */
TbSymbolNativeProfiles_t *tb_symbol_native_profiles_create(TbSymbolNativeProfilesConfig_t config);
bool tb_symbol_native_profiles_context(const TbSymbolNativeProfiles_t *profiles,
    TbSymbolNativeContext_t *context);
TbSymbolOutcome_e tb_symbol_native_profiles_publish(TbSymbolNativeProfiles_t *profiles,
    TbSymbolNativeProfileCandidate_t candidate);
/* Metadata only. Resolving eligibility supplies no authorization or operation.
 * Stopped dispatch evidence expires on a new stop; frame changes can obtain a
 * fresh binding while existing queued guards retain their captured generation. */
bool tb_symbol_native_profiles_resolve(const TbSymbolNativeProfiles_t *profiles,
    const TbSymbolPreparedView_t *selection, TbSymbolNativeResolved_t *resolved);
/* Common consumer callback: process/instance identity can be reported while
 * running, independently of stopped resolution and permission. */
bool tb_symbol_native_profiles_current(void *profiles, const TbSymbolRuntimeBinding_t *binding,
    TbSymbolRuntimeContext_t *current);
void tb_symbol_native_profiles_close(TbSymbolNativeProfiles_t *profiles, uint64_t context);
void tb_symbol_native_profiles_clear(TbSymbolNativeProfiles_t *profiles);
void tb_symbol_native_profiles_destroy(TbSymbolNativeProfiles_t *profiles);

#endif // THE_BUGGER_SYMBOL_NATIVE_PROFILES_H
