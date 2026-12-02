#include "symbol/runtime_images.h"

#include <stdlib.h>

typedef struct runtime_image {
    struct runtime_image         *next;
    TbSymbolRuntimeImageRequest_t proof;
    uint64_t                      identity;
    size_t                        charge;
    TbSymbolRuntimeBinding_t      sections[];
} RuntimeImage_t;

struct tb_symbol_runtime_images {
    TbSymbolBudget_t *account;
    uint64_t         *identities;
    size_t            image_limit;
    size_t            section_limit;
    size_t            images;
    size_t            references;
    RuntimeImage_t   *first;
};

static bool same_epoch(TbSymbolRuntimeContext_t a, TbSymbolRuntimeContext_t b)
{
    return a.generation.session == b.generation.session && a.process == b.process &&
           a.target_revision == b.target_revision && a.mappings_revision == b.mappings_revision &&
           a.stopped && b.stopped && (!b.instance || a.instance == b.instance) &&
           (!b.instance_revision || a.instance_revision == b.instance_revision);
}


static bool overlaps(uint64_t first, uint64_t first_bytes, uint64_t second, uint64_t second_bytes)
{
    return first >= second ? first - second < second_bytes : second - first < first_bytes;
}


static bool same_capture(TbSymbolArtifactCapture_t a, TbSymbolArtifactCapture_t b)
{
    return a.context == b.context && a.content == b.content && a.content_revision == b.content_revision &&
           a.slot == b.slot && a.backing.bytes == b.backing.bytes &&
           a.backing.key.device == b.backing.key.device && a.backing.key.inode == b.backing.key.inode;
}


TbSymbolRuntimeImages_t *tb_symbol_runtime_images_create(TbSymbolBudget_t *frontend,
                                                         TbSymbolBudget_t *prepared, size_t images,
                                                         size_t sections, uint64_t *identities)
{
    if (!frontend || !prepared || !identities || !images || images > TB_SYMBOL_RUNTIME_IMAGES ||
        !sections || sections > TB_SYMBOL_RUNTIME_SECTIONS ||
        prepared == frontend || prepared->limit > TB_SYMBOL_PREPARED_LIMIT)
        return NULL;

    TbSymbolBudget_t *parent = prepared;
    for (unsigned i = 0; parent && parent != frontend && i < 4; ++i)
        parent = parent->parent;
    if (parent != frontend || !tb_symbol_budget_reserve(prepared, sizeof(TbSymbolRuntimeImages_t)))
        return NULL;

    TbSymbolRuntimeImages_t *owner = calloc(1, sizeof(*owner));
    if (!owner) {
        (void)tb_symbol_budget_release(prepared, sizeof(*owner));
        return NULL;
    }
    *owner = (TbSymbolRuntimeImages_t) {
        .account       = prepared,
        .references    = 1,
        .identities    = identities,
        .image_limit   = images,
        .section_limit = sections
    };

    return owner;
}


bool tb_symbol_runtime_image_instance_current(const TbSymbolRuntimeImages_t *owner,
    const TbSymbolRuntimeBinding_t *binding, TbSymbolRuntimeContext_t current)
{
    /* Installed breakpoint ownership survives execution. This metadata query
     * deliberately supplies no stopped address resolution or read permission. */
    current.stopped = true;
    return tb_symbol_runtime_image_current(owner, binding, current);
}


void tb_symbol_runtime_image_withdraw(TbSymbolRuntimeImages_t *owner, uint64_t identity)
{
    if (!owner)
        return;

    RuntimeImage_t **link = &owner->first;
    while (*link && (*link)->identity != identity)
        link = &(*link)->next;
    RuntimeImage_t *image = *link;
    if (!image)
        return;

    *link         = image->next;
    size_t charge = image->charge;
    free(image);
    --owner->images;
    (void)tb_symbol_budget_release(owner->account, charge);
}


void tb_symbol_runtime_images_clear(TbSymbolRuntimeImages_t *owner)
{
    if (!owner)
        return;

    while (owner->first)
        tb_symbol_runtime_image_withdraw(owner, owner->first->identity);
}


bool tb_symbol_runtime_images_retain(TbSymbolRuntimeImages_t *owner, TbSymbolBudget_t *prepared)
{
    if (!owner || owner->account != prepared || owner->references == SIZE_MAX)
        return false;

    ++owner->references;
    return true;
}


void tb_symbol_runtime_images_release(TbSymbolRuntimeImages_t *owner)
{
    if (owner && owner->references > 1)
        --owner->references;
}


bool tb_symbol_runtime_images_destroy(TbSymbolRuntimeImages_t *owner)
{
    if (!owner)
        return true;
    if (owner->references != 1)
        return false;

    TbSymbolBudget_t *account = owner->account;
    tb_symbol_runtime_images_clear(owner);
    free(owner);
    (void)tb_symbol_budget_release(account, sizeof(TbSymbolRuntimeImages_t));

    return true;
}


void tb_symbol_runtime_images_close(TbSymbolRuntimeImages_t *owner, uint64_t context)
{
    if (!owner)
        return;

    RuntimeImage_t *image = owner->first;
    while (image) {
        RuntimeImage_t *next = image->next;
        if (image->proof.capture.context == context)
            tb_symbol_runtime_image_withdraw(owner, image->identity);
        image = next;
    }
}


TbSymbolOutcome_e tb_symbol_runtime_image_publish(TbSymbolRuntimeImages_t      *owner,
                                                  TbSymbolRuntimeImageRequest_t request, uint64_t *identity)
{
    if (!owner || !identity || !request.capture.context || !request.capture.content ||
        !request.capture.content_revision || !request.capture.slot || !request.capture.backing.bytes ||
        !request.context.generation.session || !request.context.process || !request.context.instance ||
        !request.context.instance_revision || !request.context.mappings_revision ||
        !request.context.target_revision || !request.context.stopped || !request.correspondence ||
        !request.instance_evidence || !request.mapping_evidence ||
        (request.profile != TB_SYMBOL_MAPPING_REVIEWED && request.profile != TB_SYMBOL_MAPPING_BACKEND))
        return TB_SYMBOL_MALFORMED;
    if (request.matching_instances != 1) {
        RuntimeImage_t *image = owner->first;
        while (image) {
            RuntimeImage_t *next = image->next;
            if (image->proof.capture.content == request.capture.content)
                tb_symbol_runtime_image_withdraw(owner, image->identity);
            image = next;
        }
        return TB_SYMBOL_UNSUPPORTED;
    }
    if (!request.sections || !request.section_count || request.section_count > owner->section_limit ||
        request.section_count > (SIZE_MAX - sizeof(RuntimeImage_t)) / sizeof(TbSymbolRuntimeBinding_t))
        return TB_SYMBOL_RESOURCE_FAILURE;

    uint64_t replaced = 0;
    for (RuntimeImage_t *image = owner->first; image; image = image->next) {
        if (image->proof.capture.content != request.capture.content)
            continue;
        if (image->proof.context.process != request.context.process ||
            image->proof.context.instance != request.context.instance ||
            image->proof.context.instance_revision != request.context.instance_revision) {
            RuntimeImage_t *affected = owner->first;
            while (affected) {
                RuntimeImage_t *next = affected->next;
                if (affected->proof.capture.content == request.capture.content)
                    tb_symbol_runtime_image_withdraw(owner, affected->identity);
                affected = next;
            }
            return TB_SYMBOL_UNSUPPORTED;
        }
        if (image->proof.capture.context == request.capture.context)
            replaced = image->identity;
    }
    if ((!replaced && owner->images == owner->image_limit) || *owner->identities == UINT64_MAX)
        return TB_SYMBOL_RESOURCE_FAILURE;

    for (size_t i = 0; i < request.section_count; ++i) {
        TbSymbolRuntimeBinding_t section = request.sections[i];
        if (!same_capture(section.capture, request.capture) ||
            !same_epoch(section.context, request.context) ||
            section.context.instance != request.context.instance ||
            section.context.instance_revision != request.context.instance_revision ||
            section.profile != request.profile || section.correspondence != request.correspondence ||
            section.instance_evidence != request.instance_evidence ||
            section.mapping_evidence != request.mapping_evidence || section.receipt || !section.bytes ||
            (section.address_bytes != 4 && section.address_bytes != 8))
            return TB_SYMBOL_MALFORMED;

        uint64_t maximum = section.address_bytes == 8 ? UINT64_MAX : UINT32_MAX;
        if (section.artifact_begin > maximum || section.runtime_begin > maximum ||
            section.bytes - 1 > maximum - section.artifact_begin ||
            section.bytes - 1 > maximum - section.runtime_begin)
            return TB_SYMBOL_MALFORMED;
        if (i && request.sections[i - 1].section >= section.section)
            return TB_SYMBOL_UNSUPPORTED;
        for (size_t j = 0; j < i; ++j) {
            TbSymbolRuntimeBinding_t previous = request.sections[j];
            if (overlaps(section.artifact_begin, section.bytes, previous.artifact_begin, previous.bytes) ||
                overlaps(section.runtime_begin, section.bytes, previous.runtime_begin, previous.bytes))
                return TB_SYMBOL_UNSUPPORTED;
        }
    }

    size_t charge = sizeof(RuntimeImage_t) + request.section_count * sizeof(TbSymbolRuntimeBinding_t);
    if (!tb_symbol_budget_reserve(owner->account, charge))
        return TB_SYMBOL_RESOURCE_FAILURE;

    RuntimeImage_t *candidate = calloc(1, charge);
    if (!candidate) {
        (void)tb_symbol_budget_release(owner->account, charge);
        return TB_SYMBOL_RESOURCE_FAILURE;
    }
    candidate->proof          = request;
    candidate->proof.sections = candidate->sections;
    candidate->identity       = ++*owner->identities;
    candidate->charge         = charge;
    for (size_t i = 0; i < request.section_count; ++i) {
        candidate->sections[i] = request.sections[i];
        candidate->sections[i].receipt = candidate->identity;
    }

    tb_symbol_runtime_image_withdraw(owner, replaced);
    candidate->next = owner->first;
    owner->first    = candidate;
    ++owner->images;
    *identity = candidate->identity;

    return TB_SYMBOL_SUCCESS;
}


TbSymbolOutcome_e tb_symbol_runtime_image_binding(const TbSymbolRuntimeImages_t *owner,
    TbSymbolRuntimeSelection_t selection, TbSymbolRuntimeContext_t current, TbSymbolRuntimeBinding_t *binding)
{
    if (!owner || !binding || !selection.receipt)
        return TB_SYMBOL_MALFORMED;

    for (RuntimeImage_t *image = owner->first; image; image = image->next) {
        if (image->identity != selection.receipt)
            continue;
        if (!same_epoch(image->proof.context, current))
            return TB_SYMBOL_STALE;
        for (size_t i = 0; i < image->proof.section_count; ++i) {
            if (image->sections[i].section != selection.section)
                continue;
            TbSymbolRuntimeBinding_t candidate  = image->sections[i];
            candidate.context                   = current;
            candidate.context.instance          = image->proof.context.instance;
            candidate.context.instance_revision = image->proof.context.instance_revision;
            *binding                            = candidate;
            return TB_SYMBOL_SUCCESS;
        }
        return TB_SYMBOL_UNSUPPORTED;
    }

    return TB_SYMBOL_STALE;
}


bool tb_symbol_runtime_image_current(const TbSymbolRuntimeImages_t  *owner,
                                     const TbSymbolRuntimeBinding_t *binding,
                                     TbSymbolRuntimeContext_t        current)
{
    if (!owner || !binding || !binding->receipt || !same_epoch(binding->context, current))
        return false;

    for (RuntimeImage_t *image = owner->first; image; image = image->next) {
        if (image->identity != binding->receipt || !same_capture(image->proof.capture, binding->capture) ||
            image->proof.context.instance != binding->context.instance ||
            image->proof.context.instance_revision != binding->context.instance_revision)
            continue;
        TbSymbolRuntimeBinding_t selected;
        if (tb_symbol_runtime_image_binding(owner, (TbSymbolRuntimeSelection_t) {
            .receipt = image->identity,
            .section = binding->section
        }, current, &selected) !=
            TB_SYMBOL_SUCCESS)
            return false;
        return selected.profile == binding->profile && selected.correspondence == binding->correspondence &&
               selected.instance_evidence == binding->instance_evidence &&
               selected.mapping_evidence == binding->mapping_evidence &&
               selected.section == binding->section && selected.artifact_begin == binding->artifact_begin &&
               selected.runtime_begin == binding->runtime_begin && selected.bytes == binding->bytes &&
               selected.address_bytes == binding->address_bytes;
    }

    return false;
}
