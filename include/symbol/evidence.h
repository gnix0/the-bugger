#ifndef THE_BUGGER_SYMBOL_EVIDENCE_H
#define THE_BUGGER_SYMBOL_EVIDENCE_H

#include "symbol/artifact.h"
#include "symbol/identity.h"

typedef struct tb_symbol_evidence TbSymbolEvidence_t;
typedef struct tb_symbol_evidence_fact TbSymbolEvidenceFact_t;
typedef struct tb_symbol_evidence_build TbSymbolEvidenceBuild_t;

typedef struct {
    uint64_t sequence;
} TbSymbolEvidenceIds_t;

typedef enum {
    TB_SYMBOL_CLAIM_ELF_DIRECTORY,
    TB_SYMBOL_CLAIM_ELF_SYMBOLS,
    TB_SYMBOL_CLAIM_DWARF_STRUCTURE,
    TB_SYMBOL_CLAIM_DWARF_SEMANTICS,
    TB_SYMBOL_CLAIM_DWARF_NAMES,
    TB_SYMBOL_CLAIM_DWARF_SOURCE,
    TB_SYMBOL_CLAIM_DISCOVERY_INVENTORY,
    TB_SYMBOL_CLAIM_LOCATION,
    TB_SYMBOL_CLAIM_ADDRESS_TABLE,
    TB_SYMBOL_CLAIM_SCALAR,
    TB_SYMBOL_CLAIM_COMPILED_LINE
} TbSymbolEvidenceKind_e;

typedef enum {
    TB_SYMBOL_CLAIM_COMPLETE,
    TB_SYMBOL_CLAIM_ABSENT,
    TB_SYMBOL_CLAIM_PARTIAL,
    TB_SYMBOL_CLAIM_UNSUPPORTED
} TbSymbolEvidenceCoverage_e;

/* Section-relative validated scope, never an artifact/runtime address. A valid
 * record narrows the scope to that exact physical definition. selector identifies
 * the examined attribute/profile within kind; zero denotes that kind's complete
 * specified scope. Extent and selector are claims from the validated producer,
 * not validation performed by this ownership layer. No unexamined attributes. */
typedef struct {
    TbSymbolEvidenceKind_e     kind;
    TbSymbolEvidenceCoverage_e coverage;
    TbSymbolRecordId_t         record;
    uint64_t                   section;
    uint64_t                   offset;
    uint64_t                   length;
    uint64_t                   section_bytes;
    uint64_t                   selector;
} TbSymbolEvidenceClaim_t;

typedef struct {
    size_t facts;
    size_t builds;
    size_t claims;
    size_t dependencies;
} TbSymbolEvidenceLimits_t;

typedef struct {
    TbSymbolBudget_t *frontend;
    TbSymbolBudget_t *evidence;
    TbSymbolBudget_t *construction;
} TbSymbolEvidenceBudgets_t;

typedef struct {
    TbSymbolWorkIdentity_t    request;
    uint64_t                  process_generation;
    uint64_t                  identity;
    TbSymbolArtifactCapture_t capture;
} TbSymbolEvidencePlan_t;

typedef struct {
    uint64_t                       context;
    TbSymbolWorkIdentity_t         request;
    uint64_t                       process_generation;
    const TbSymbolEvidenceClaim_t *claims;
    size_t                         claim_count;
    TbSymbolEvidenceFact_t *const *dependencies;
    size_t                         dependency_count;
} TbSymbolEvidenceRequest_t;

/* Frontend ownership, independently of decoder/cache/helper lifetimes. Accounts
 * must be descendants of frontend, remain alive and obey subsidiary ceilings.
 * All ownership capacities are explicit; policy supplies bounded startup defaults.
 * Identity domain never resets while facts or historical metadata remain visible. */
TbSymbolEvidence_t *tb_symbol_evidence_create(TbSymbolArtifacts_t *artifacts,
    TbSymbolEvidenceIds_t *identities, TbSymbolEvidenceBudgets_t budgets, TbSymbolEvidenceLimits_t limits);
bool tb_symbol_evidence_destroy(TbSymbolEvidence_t *owner);
/* Reserves candidate and fact capacity before evidence construction. Claims/input dependency
 * array stay borrowed unchanged through finish/discard; direct facts are pinned.
 * Caller has decoded/validated these typed claims for the exact captured scope.
 * No opaque payload, wire decoding, discovery or worker submission occurs here. */
TbSymbolOutcome_e tb_symbol_evidence_begin(TbSymbolEvidence_t *owner, TbSymbolEvidenceRequest_t request,
    TbSymbolEvidencePlan_t *plan, TbSymbolEvidenceBuild_t **build);
/* 1..256 metadata actions: copy/validate claims and flatten exact transitive
 * dependencies without recursion. SUCCESS is a complete candidate, not a fact.
 * Unsupported/absent/partial coverage remains explicit, not a failed request. */
TbSymbolOutcome_e tb_symbol_evidence_step(TbSymbolEvidenceBuild_t *build, unsigned steps);
/* Exact work/process match plus caller-confirmed worker release/reap (or proven
 * nonadmission) required. Wrong identity consumes nothing. A matching call consumes
 * the build even on failure; SUCCESS requires completed construction and current
 * inventory/dependencies. Only then is an immutable fact published atomically. */
TbSymbolOutcome_e tb_symbol_evidence_finish(TbSymbolEvidenceBuild_t *build,
    TbSymbolEvidencePlan_t completion, TbSymbolOutcome_e outcome,
    TbSymbolEvidenceFact_t **fact);
void tb_symbol_evidence_cancel(TbSymbolEvidenceBuild_t *build);
/* No worker ownership is retired by this API. Call after exact retirement proof. */
void tb_symbol_evidence_discard(TbSymbolEvidenceBuild_t *build);
bool tb_symbol_evidence_retain(TbSymbolEvidenceFact_t *fact);
void tb_symbol_evidence_release(TbSymbolEvidenceFact_t *fact);
bool tb_symbol_evidence_current(const TbSymbolEvidenceFact_t *fact);
bool tb_symbol_evidence_withdraw(TbSymbolEvidenceFact_t *fact);
/* Borrowed immutable views require current evidence. Inventory revision changes
 * alone preserve content facts; query membership has a separate strict capture.
 * current checks at most the configured flattened-dependency capacity, with no
 * recursion, file access or decoder calls. It grants no action/access authority. */
bool tb_symbol_evidence_view(const TbSymbolEvidenceFact_t *fact, TbSymbolEvidencePlan_t *plan,
    const TbSymbolEvidenceClaim_t **claims, size_t *count);
/* One retired dependency or fact allocation per call. Deferred ownership remains
 * charged; destruction fails until all builds/facts/retirement work are released. */
bool tb_symbol_evidence_collect(TbSymbolEvidence_t *owner);

#endif // THE_BUGGER_SYMBOL_EVIDENCE_H
