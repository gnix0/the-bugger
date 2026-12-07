#include "symbol/native_profiles.h"

#include <stdlib.h>
#include <string.h>

typedef struct native_profile {
    struct native_profile       *next;
    TbSymbolArtifactCapture_t    capture;
    TbSymbolNativeContext_t      context;
    uint64_t                     receipt;
    uint64_t                     representation;
    size_t                       count;
    size_t                       charge;
    TbSymbolNativeImageView_t     sections[];
} NativeProfile_t;

struct tb_symbol_native_profiles {
    TbSymbolNativeProfilesConfig_t config;
    NativeProfile_t               *first;
    size_t                         count;
};

static bool same_generation(TbGdbGeneration_t a, TbGdbGeneration_t b)
{
    return a.session == b.session && a.stop == b.stop && a.context == b.context;
}


static bool same_process(TbSymbolNativeContext_t a, TbSymbolNativeContext_t b)
{
    return a.pid == b.pid && a.current.generation.session == b.current.generation.session &&
           a.current.process == b.current.process && a.current.target_revision == b.current.target_revision &&
           a.current.mappings_revision == b.current.mappings_revision;
}


static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.content == b.content && a.content_revision == b.content_revision &&
           a.slot == b.slot && a.backing.bytes == b.backing.bytes &&
           a.backing.key.device == b.backing.key.device && a.backing.key.inode == b.backing.key.inode;
}


static bool available(const TbSymbolNativeProfiles_t *profiles, TbSymbolArtifactCapture_t capture)
{
    TbSymbolArtifactInfo_t info;
    return tb_symbol_artifact_info(profiles->config.artifacts, capture.context, &info) &&
           info.state == TB_SYMBOL_ARTIFACT_RETAINED && info.content == capture.content &&
           info.content_revision == capture.content_revision && info.bytes == capture.backing.bytes;
}


static NativeProfile_t *find_profile(const TbSymbolNativeProfiles_t *profiles, uint64_t context)
{
    for (NativeProfile_t *profile = profiles->first; profile; profile = profile->next) {
        if (profile->capture.context == context)
            return profile;
    }
    return NULL;
}


static const TbSymbolBudget_t *budget_root(const TbSymbolBudget_t *account)
{
    for (unsigned i = 0; account && i < 4; ++i) {
        if (!account->parent)
            return account;
        account = account->parent;
    }
    return NULL;
}


TbSymbolNativeProfiles_t *tb_symbol_native_profiles_create(TbSymbolNativeProfilesConfig_t config)
{
    if (!config.artifacts || !config.images || !config.prepared || !config.construction ||
        !config.identities || !config.current || !config.prepared->parent || !config.construction->parent ||
        !budget_root(config.prepared) || budget_root(config.prepared) != budget_root(config.construction) ||
        config.prepared->limit > TB_SYMBOL_PREPARED_LIMIT ||
        !tb_symbol_budget_reserve(config.prepared, sizeof(TbSymbolNativeProfiles_t)))
        return NULL;

    TbSymbolNativeProfiles_t *profiles = calloc(1, sizeof(*profiles));
    if (!profiles) {
        (void)tb_symbol_budget_release(config.prepared, sizeof(*profiles));
        return NULL;
    }
    profiles->config = config;
    return profiles;
}


bool tb_symbol_native_profiles_context(const TbSymbolNativeProfiles_t *profiles,
    TbSymbolNativeContext_t *context)
{
    if (!profiles || !context)
        return false;
    TbSymbolNativeContext_t candidate;
    if (!profiles->config.current(profiles->config.user, &candidate) || candidate.pid <= 1 ||
        !candidate.current.stopped || candidate.qualification != TB_GDB_GUARD_QUALIFIED ||
        !candidate.current.generation.session || !candidate.current.process ||
        !candidate.current.target_revision || !candidate.current.mappings_revision)
        return false;
    *context = candidate;
    return true;
}


static void release_profile(TbSymbolNativeProfiles_t *profiles, NativeProfile_t *profile)
{
    tb_symbol_runtime_image_withdraw(profiles->config.images, profile->receipt);
    size_t charge = profile->charge;
    free(profile);
    (void)tb_symbol_budget_release(profiles->config.prepared, charge);
    --profiles->count;
}


static void withdraw_expired(TbSymbolNativeProfiles_t *profiles, TbSymbolNativeContext_t current)
{
    NativeProfile_t **link = &profiles->first;
    while (*link) {
        NativeProfile_t *profile = *link;
        if (!same_process(profile->context, current) || !available(profiles, profile->capture)) {
            *link = profile->next;
            release_profile(profiles, profile);
        } else
            link = &profile->next;
    }
}


static bool candidate_valid(TbSymbolNativeProfileCandidate_t candidate)
{
    const TbSymbolNativeImageInventory_t *inventory = &candidate.inventory;
    if (!inventory->entries || !inventory->count || inventory->count > inventory->capacity ||
        inventory->count > TB_SYMBOL_RUNTIME_SECTIONS)
        return false;

    for (size_t i = 0; i < inventory->count; ++i) {
        const TbSymbolNativeImageView_t *row = &inventory->entries[i];
        if (row->pid != candidate.context.pid || row->executable.bytes != candidate.capture.backing.bytes ||
            !row->executable.key.inode || !row->section || !row->bytes || !row->entry)
            return false;
        if (i && (row->section <= inventory->entries[i - 1].section ||
            row->entry != inventory->entries[0].entry ||
            row->executable.key.device != inventory->entries[0].executable.key.device ||
            row->executable.key.inode != inventory->entries[0].executable.key.inode))
            return false;
    }
    return true;
}


static void withdraw_changed_image(TbSymbolNativeProfiles_t *profiles,
    TbSymbolNativeProfileCandidate_t request)
{
    const TbSymbolNativeImageView_t *selected = &request.inventory.entries[0];
    NativeProfile_t **link = &profiles->first;
    while (*link) {
        NativeProfile_t *profile = *link;
        const TbSymbolNativeImageView_t *previous = &profile->sections[0];
        if (profile->capture.content == request.capture.content &&
            (selected->executable.key.device != previous->executable.key.device ||
             selected->executable.key.inode != previous->executable.key.inode ||
             selected->entry != previous->entry)) {
            *link = profile->next;
            release_profile(profiles, profile);
        } else
            link = &profile->next;
    }
}


static bool same_inventory(const NativeProfile_t *profile, TbSymbolNativeProfileCandidate_t request)
{
    if (!profile || !same_capture(profile->capture, request.capture) ||
        !same_process(profile->context, request.context) || profile->count != request.inventory.count)
        return false;

    for (size_t i = 0; i < profile->count; ++i) {
        const TbSymbolNativeImageView_t *before = &profile->sections[i];
        const TbSymbolNativeImageView_t *after  = &request.inventory.entries[i];
        if (before->pid != after->pid || before->executable.key.device != after->executable.key.device ||
            before->executable.key.inode != after->executable.key.inode ||
            before->executable.bytes != after->executable.bytes || before->entry != after->entry ||
            before->section != after->section || before->artifact_begin != after->artifact_begin ||
            before->runtime_begin != after->runtime_begin || before->bytes != after->bytes ||
            before->readable != after->readable || before->writable != after->writable ||
            before->executable_mapping != after->executable_mapping ||
            before->executable_section != after->executable_section)
            return false;
    }
    return true;
}


TbSymbolOutcome_e tb_symbol_native_profiles_publish(TbSymbolNativeProfiles_t *profiles,
    TbSymbolNativeProfileCandidate_t request)
{
    if (!profiles || !candidate_valid(request))
        return TB_SYMBOL_MALFORMED;

    TbSymbolNativeContext_t current;
    if (!tb_symbol_native_profiles_context(profiles, &current) ||
        !same_process(request.context, current) ||
        !same_generation(request.context.current.generation, current.current.generation) ||
        !available(profiles, request.capture))
        return TB_SYMBOL_STALE;

    withdraw_expired(profiles, current);
    withdraw_changed_image(profiles, request);
    NativeProfile_t *previous = find_profile(profiles, request.capture.context);
    if (same_inventory(previous, request)) {
        /* Fresh helper verification renews stopped dispatch eligibility without
         * replacing the immutable instance receipt held by installed breakpoints.
         * Queued operations still compare their exact stop/frame generation. */
        previous->context.current.generation = current.current.generation;
        previous->context.current.stopped = current.current.stopped;
        return TB_SYMBOL_SUCCESS;
    }

    size_t count = request.inventory.count;
    if ((!previous && profiles->count == TB_SYMBOL_RUNTIME_IMAGES) ||
        count > (SIZE_MAX - sizeof(NativeProfile_t)) / sizeof(TbSymbolNativeImageView_t) ||
        count > SIZE_MAX / sizeof(TbSymbolRuntimeBinding_t) ||
        *profiles->config.identities > UINT64_MAX - 7)
        return TB_SYMBOL_RESOURCE_FAILURE;

    size_t charge = sizeof(NativeProfile_t) + count * sizeof(TbSymbolNativeImageView_t);
    size_t temporary = count * sizeof(TbSymbolRuntimeBinding_t);
    if (!tb_symbol_budget_reserve(profiles->config.prepared, charge))
        return TB_SYMBOL_RESOURCE_FAILURE;
    NativeProfile_t *candidate = calloc(1, charge);
    if (!candidate) {
        (void)tb_symbol_budget_release(profiles->config.prepared, charge);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    if (!tb_symbol_budget_reserve(profiles->config.construction, temporary)) {
        free(candidate);
        (void)tb_symbol_budget_release(profiles->config.prepared, charge);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    TbSymbolRuntimeBinding_t *sections = calloc(count, sizeof(*sections));
    if (!sections) {
        free(candidate);
        (void)tb_symbol_budget_release(profiles->config.prepared, charge);
        (void)tb_symbol_budget_release(profiles->config.construction, temporary);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }

    candidate->capture = request.capture;
    candidate->context = current;
    candidate->count = count;
    candidate->charge = charge;
    memcpy(candidate->sections, request.inventory.entries, count * sizeof(TbSymbolNativeImageView_t));
    uint64_t instance = 0;
    uint64_t instance_revision = 0;
    for (NativeProfile_t *profile = profiles->first; profile; profile = profile->next) {
        if (profile->capture.content == request.capture.content && same_process(profile->context, current) &&
            profile->sections[0].executable.key.device == candidate->sections[0].executable.key.device &&
            profile->sections[0].executable.key.inode == candidate->sections[0].executable.key.inode &&
            profile->sections[0].entry == candidate->sections[0].entry) {
            instance = profile->context.current.instance;
            instance_revision = profile->context.current.instance_revision;
            break;
        }
    }
    if (!instance) {
        instance = ++*profiles->config.identities;
        instance_revision = 1;
    }
    candidate->context.current.instance = instance;
    candidate->context.current.instance_revision = instance_revision;
    uint64_t correspondence = ++*profiles->config.identities;
    uint64_t instance_evidence = ++*profiles->config.identities;
    uint64_t mapping_evidence = ++*profiles->config.identities;
    candidate->representation = ++*profiles->config.identities;

    for (size_t i = 0; i < count; ++i) {
        TbSymbolNativeImageView_t row = candidate->sections[i];
        sections[i] = (TbSymbolRuntimeBinding_t) {
            .capture           = request.capture,
            .context           = candidate->context.current,
            .profile           = TB_SYMBOL_MAPPING_BACKEND,
            .correspondence    = correspondence,
            .instance_evidence = instance_evidence,
            .mapping_evidence  = mapping_evidence,
            .section           = row.section,
            .artifact_begin    = row.artifact_begin,
            .runtime_begin     = row.runtime_begin,
            .bytes             = row.bytes,
            .address_bytes     = 8
        };
    }

    TbSymbolNativeContext_t final;
    TbSymbolOutcome_e outcome = TB_SYMBOL_STALE;
    if (tb_symbol_native_profiles_context(profiles, &final) && same_process(current, final) &&
        same_generation(current.current.generation, final.current.generation) &&
        available(profiles, request.capture)) {
        outcome = tb_symbol_runtime_image_publish(profiles->config.images, (TbSymbolRuntimeImageRequest_t) {
            .capture            = request.capture,
            .context            = candidate->context.current,
            .profile            = TB_SYMBOL_MAPPING_BACKEND,
            .correspondence     = correspondence,
            .instance_evidence  = instance_evidence,
            .mapping_evidence   = mapping_evidence,
            .matching_instances = 1,
            .sections           = sections,
            .section_count      = count
        }, &candidate->receipt);
    }
    free(sections);
    (void)tb_symbol_budget_release(profiles->config.construction, temporary);
    if (outcome != TB_SYMBOL_SUCCESS) {
        free(candidate);
        (void)tb_symbol_budget_release(profiles->config.prepared, charge);
        return outcome;
    }

    NativeProfile_t **link = &profiles->first;
    while (*link && *link != previous)
        link = &(*link)->next;
    candidate->next = previous ? previous->next : NULL;
    *link = candidate;
    ++profiles->count;
    if (previous)
        release_profile(profiles, previous);
    return TB_SYMBOL_SUCCESS;
}


bool tb_symbol_native_profiles_current(void *user, const TbSymbolRuntimeBinding_t *binding,
    TbSymbolRuntimeContext_t *current)
{
    const TbSymbolNativeProfiles_t *profiles = user;
    if (!profiles || !binding || !current)
        return false;
    NativeProfile_t *profile = find_profile(profiles, binding->capture.context);
    TbSymbolNativeContext_t now;
    if (!profile || profile->receipt != binding->receipt ||
        !same_capture(profile->capture, binding->capture) ||
        !available(profiles, profile->capture) ||
        !profiles->config.current(profiles->config.user, &now) ||
        now.qualification == TB_GDB_GUARD_DISQUALIFIED || !same_process(profile->context, now))
        return false;

    now.current.instance = profile->context.current.instance;
    now.current.instance_revision = profile->context.current.instance_revision;
    if (!tb_symbol_runtime_image_instance_current(profiles->config.images, binding, now.current))
        return false;
    *current = now.current;
    return true;
}


bool tb_symbol_native_profiles_resolve(const TbSymbolNativeProfiles_t *profiles,
    const TbSymbolPreparedView_t *selection, TbSymbolNativeResolved_t *resolved)
{
    if (!profiles || !selection || !resolved)
        return false;
    NativeProfile_t *profile = find_profile(profiles, selection->capture.context);
    TbSymbolNativeContext_t now;
    if (!profile || !same_capture(profile->capture, selection->capture) ||
        !available(profiles, selection->capture) || !tb_symbol_native_profiles_context(profiles, &now) ||
        !same_process(profile->context, now) ||
        profile->context.current.generation.stop != now.current.generation.stop)
        return false;
    now.current.instance = profile->context.current.instance;
    now.current.instance_revision = profile->context.current.instance_revision;
    for (size_t i = 0; i < profile->count; ++i) {
        if (profile->sections[i].section != selection->location.section)
            continue;
        TbSymbolNativeResolved_t candidate = {
            .images         = profiles->config.images,
            .current        = now.current,
            .section        = profile->sections[i],
            .representation = profile->representation
        };
        if (tb_symbol_runtime_image_binding(profiles->config.images, (TbSymbolRuntimeSelection_t) {
            .receipt = profile->receipt,
            .section = selection->location.section
        }, now.current, &candidate.binding) != TB_SYMBOL_SUCCESS)
            return false;
        *resolved = candidate;
        return true;
    }
    return false;
}


void tb_symbol_native_profiles_close(TbSymbolNativeProfiles_t *profiles, uint64_t context)
{
    if (!profiles)
        return;
    NativeProfile_t **link = &profiles->first;
    while (*link) {
        NativeProfile_t *profile = *link;
        if (profile->capture.context == context) {
            *link = profile->next;
            release_profile(profiles, profile);
        } else
            link = &profile->next;
    }
}


void tb_symbol_native_profiles_clear(TbSymbolNativeProfiles_t *profiles)
{
    if (!profiles)
        return;
    while (profiles->first)
        tb_symbol_native_profiles_close(profiles, profiles->first->capture.context);
}


void tb_symbol_native_profiles_destroy(TbSymbolNativeProfiles_t *profiles)
{
    if (!profiles)
        return;
    tb_symbol_native_profiles_clear(profiles);
    TbSymbolBudget_t *account = profiles->config.prepared;
    free(profiles);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolNativeProfiles_t));
}
