# Native Symbol Engine

## Status and scope

This is the accepted design and implementation plan for native symbol discovery
and F07. It defines the subsystem contracts; implementation and acceptance
progress are distinguished below. The accepted decision set is
**1A / 2A / 3A / 4A / 5A / 6B / 7A**, including cancellable Console review, centralized command provenance, safe retirement while running
and close-on-exec for received descriptors. Planning approval establishes no
implementation completion, production verification, physical validation or F07
acceptance. The [SE11 offline consumer](architecture.md#offline-artifact-and-source-workspace-se11)
now connects the foundations to explicit artifact searches, exact-record details
and recorded Source browsing. Its [host closeout](validation.md#se11-host-delivery-closeout--2026-12-01)
records complete local verification separately from human visual review, live
consumer acceptance and physical qualification.
SE01 now provides the [independent bounded primitives](architecture.md#symbol-engine-primitives-se01);
SE02 adds the [supervised helper foundation](architecture.md#symbol-engine-helper-se02).
SE03 has [artifact resource components](architecture.md#artifact-admission-accounting-se03-partial)
for admission accounting, private byte copying and complete backing equality,
with supervised storage dispatch, explicit size grants and a frontend ownership
registry for contexts, backing leases and scoped sharing. SE04 adds
[scoped ELF validation](architecture.md#supervised-elf-validation-se04-partial),
and SE05 provides structural DWARF decoding through
[selected text dependencies](architecture.md#selected-text-attributes-se05-partial).
SE06 provides [direct entry facts](architecture.md#direct-dwarf-entry-facts-se06-partial)
with [scoped links](architecture.md#scoped-dwarf-relationship-links-se06-partial)
and [bounded relationship traversal](architecture.md#bounded-dwarf-relationship-traversal-se06-partial),
followed by [inherited attribute owners](architecture.md#inherited-dwarf-attribute-owners-se06-partial),
[full inherited text agreement](architecture.md#inherited-dwarf-text-agreement-se06-partial)
and [declaration-context anchors](architecture.md#declaration-context-anchors-se06-partial)
with [recursive dependency validation](architecture.md#recursive-declaration-context-graph-se06-partial)
and [language/inline constants](architecture.md#language-and-inline-constants-se06-partial).
[Name sequence comparison](architecture.md#name-sequence-comparison-se06-partial)
provides complete byte ordering independently of component boundaries.
The supported [callable grammar](#descriptive-callable-recipes-se06) and
[concrete-inline inventories](#concrete-inline-details-se06) complete the SE06
implementation scope; composed host verification and maintainer acceptance
are recorded in the [SE06 delivery closeout](validation.md#se06-delivery-closeout--2026-11-22).
SE07 includes [line/file decoding](#line-program-foundation-se07-partial),
[code-range foundations](#code-range-foundation-se07-partial) and
[direct code attributes](#direct-code-attributes-se07-partial), with
[indexed-table association](#indexed-table-association-se07-partial) and
[code-location composition](#code-location-composition-se07-partial), plus
[source-file provenance and paths](#source-file-provenance-and-paths-se07-partial) and
[composed Source preparation and byte correspondence](#source-preparation-and-byte-correspondence-se07).
SE07 local verification and maintainer acceptance are recorded in the
[delivery closeout](validation.md#se07-delivery-closeout--2026-11-23).
Artifact Open workflow, qualified acquisition profiles, complete semantic
interpretation and consumers remain unfinished. Unknown helper operations return
Unsupported.
Verification evidence is recorded separately from integration acceptance.

The engine owns bounded project-native C17 ELF/DWARF decoding, metadata
interpretation, identity and discovery. “Native” describes the implementation,
not a restriction to Linux target artifacts. GDB/MI retains supported live
debugger operations; OpenOCD and other servers retain their responsibilities.
There is no public SDK or stable external ABI.

This document is authoritative for the subsystem's contracts and resource
policies. [Requirements](requirements.md#planned-native-symbol-discovery-f07)
define product obligations; the [roadmap](roadmap.md#native-symbol-engine-foundations)
links feature dependencies; [native subsystems](native-subsystems.md) covers
future research. [Research records](validation.md#native-symbol-engine-research-and-design--2026-11-12)
retain observations and limitations separately from design acceptance.

## Decision ledger

| Classification | Decision or obligation |
|---|---|
| Accepted design | Independent artifact, physical-definition, search, runtime-binding and action layers; no inference of authority between layers. |
| Accepted design | Supervised single helper, protected private filesystem backing, complete-content identity, bounded indexes and immutable frontend publications. |
| Accepted design | Explicit committed native searches, complete reachable ordered matches, exact selection identity and inert consumer transfer. |
| Accepted design | Local scalar interpretation of explicitly authorized object bytes; exact native Source/action integration and separately versioned saved intent. |
| Accepted design — 5A | Retire proven owned guarded DSO installations before arbitrary Console transmission; irreversible GDB-process disqualification. Review itself is cancellable without mutation. |
| Accepted clarification | Shared provenance-aware command admission and final transmission checks; safe confirmed retirement while running or refusal; every received descriptor close-on-exec. |
| Verification obligation | Actual decoder/schema/index/cache sizing, qualified acquisition coherence, backend unload/retirement behavior and consumer/safety acceptance. |
| Initially unsupported | TLS runtime resolution, ambiguous repeated-load targeting, unsupported relocations/storage, extended location evaluation and unproven backend profiles. Metadata may still describe these cases. |
| Deferred capability | ET_REL, compressed ELF/DWARF, split/supplementary DWARF, general ABI demangling, extended80/binary128, memfd and persistent caching. Each needs separate review and acceptance. |

The accepted decision set governs the contracts below as a whole. Numerical
policies appear only in [resource policy](#resource-policy) and [D04](#d04-bounded-mi-rejection-recovery).
Research recommendations do not override these decisions. In particular, the
Console study's original unapproved fallback status remains historical; later
approval selects 5A without claiming its production qualification is complete.

## Layers, ownership and identity

The architecture separates artifact acquisition and retained content; physical
definitions and metadata relationships; search/index/presentation; runtime-image
correspondence and location resolution; and action preparation/authorization/
execution. Establishing a fact in one layer establishes no permission in another.

| Component | Owns | Does not establish |
|---|---|---|
| Artifact backing | Frozen bytes, content fingerprint, storage ownership | Atomic source coherence, runtime correspondence or read permission |
| Artifact-open context | Origin, acquisition evidence, attachments, logical charge, lifetime | Equivalence to another context sharing backing |
| Physical record | Exact content and section/unit/record coordinates | Semantic equivalence from names or addresses |
| Validation evidence | Scoped claims, dependencies, revisions, provenance | Unexamined attributes or unrelated scopes |
| Decoded cache | Reconstructible interpreted metadata | Ownership of published guarantees |
| Search index | Reusable bounded discovery structures | Artifact-wide completeness with incomplete coverage |
| Published snapshot | Immutable frontend-owned accepted results | Runtime eligibility after evidence expires |
| Prepared action facts | Exact selection and action-specific validated requirements | Evaluation, read, write or execution authorization |
| Runtime binding | Selected instance, mapping, session and target evidence | Permission to access an address |

Physical identities distinguish DWARF DIEs, ELF `.symtab` entries and `.dynsym`
entries. Paths, names, signatures, source coordinates, build IDs and apparent
addresses never replace physical identity. Validated declaration, definition,
specification and abstract-origin relationships retain distinct records.
Unresolved and conflicting relationships retain their reasons rather than
silently choosing a canonical definition.

### Internal interface families

| Family | Input and result contract |
|---|---|
| Artifact lifecycle | Explicit Open/Close/Attach/Detach returns an owned context or typed failure; discovery and admission are separate from Search. |
| Validation | Requested scope and dependencies return scoped evidence; no success for unexamined attributes. |
| Search and windows | Committed query and captured inventory return a complete match plan and bounded immutable windows. |
| Details | Exact record returns full names, provenance, relationships or bounded inline-instance details within retained evidence and budgets. |
| Action preparation | Exact Source, Disassembly, breakpoint, Watch or Memory selection returns action-specific facts; no live side effect. |
| Runtime association | Exact artifact location and selected runtime instance return supported mapping evidence or an explicit unavailable reason. |
| Live dispatch | Explicit operation, prepared facts and current authorization are revalidated immediately before transmission. |
| Withdrawal | Evidence revision/invalidation removes dependent capabilities independently of cache reclamation. |

Every asynchronous interface carries request and consumer identity, captured
context revisions and applicable generations. Completion is typed success,
unsupported, cancelled, stale, resource failure, malformed input or operational
failure. An empty successful search is distinct from all these failures.

Prepared facts retain physical record, content and open-context identity,
validation dependencies and the particular action's requirements. Helper restart
alone does not invalidate independently retained valid facts. Relevant evidence
changes make dependent facts unavailable for dispatch. No fact silently binds
to a replacement record, reopened pathname or new runtime instance.

### Atomic publication and failure

1. Reserve all required ownership and accounting, including old/candidate overlap.
2. Validate the requested scope and transitive dependencies.
3. Construct and validate the complete candidate snapshot.
4. Recheck captured revisions and consumer interest.
5. Replace the old snapshot in one frontend publication step.

Cancellation, malformed metadata, allocation/serialization failure and stale
completion publish no unchecked prefix. Previously valid results remain visible
unless their own supporting evidence becomes invalid. Memory reclamation and
evidence invalidation are separate operations: cache eviction cannot revoke a
published guarantee that has independent evidence, and retained storage cannot
keep an invalid guarantee alive.

## Artifact admission and backing

Acquisition and decoding run in the supervised helper. The TUI never acquires
artifacts through a blocking execution path. Initial backing uses protected
private filesystem storage, with qualified full-file reflink where supported.
Memfd and persistent caching are future capabilities.

| Acquisition outcome | Permitted claim |
|---|---|
| Snapshot under a verified coherence contract | Coherent retained acquisition within that contract |
| Structurally validated frozen copy without coherence proof | Exact retained bytes; source point-in-time coherence unproven |
| Detectable mutation, integrity failure, malformed required structure or exhausted budget | Rejected acquisition; no usable publication |

An open descriptor, unchanged timestamps, successful hashing or successful
parsing does not prove atomic source consistency. Lower-confidence retained
bytes may support qualified offline metadata and Source browsing. Stronger
individual relationships may later be established without rewriting acquisition
history. Runtime-sensitive actions require their own sufficient evidence.

Before admission, all supported staging writers and writable mappings must be
relinquished. Transfer only permitted read-only backing descriptors. The parent
validates admission evidence and descriptor properties, explicitly rejecting
`O_PATH`. Descriptor inspection cannot prove all writers closed: this remains
a tested helper ownership invariant. Private storage protection is not a claim
of kernel-enforced immutability against arbitrary same-UID code.

Implement project-owned streaming SHA-256 independently of IPC and artifact
management. Hash complete frozen bytes; an unfinished digest is never published.
Digest and length identify deduplication candidates. Backing is shared only
after complete byte-for-byte equality verification.

### Accounting and lifecycle

Open artifacts stay pinned until explicit close. Acquisition reservations count
concurrently with retained backing. Filesystem capacity and logical admission
capacity are independent. Every independently opened artifact and attached
companion context retains its full logical charge even if backing is physically
shared. Deduplication saves physical storage, not logical admission capacity.

Ownership may be preallocated before its file size is known. An unsized ticket
cannot commit as an empty artifact: the full offered size, including explicit
zero, must be assigned before a grant permits file-data growth. Empty staging
creation does not establish admitted content. Retained storage stays named while
frontend descriptors close; final filesystem deletion runs in the helper.
Operation retirement and process reaping do not prove namespace cleanup.

When final active ownership ends, cached backing receives one full-size cache
charge. Capacity is released only after confirmed cleanup; delayed cleanup stays
accounted. Admission failure preserves existing GDB workflows.

| Event | Required transition |
|---|---|
| Artifact close | Cancel affected work; release ownership through bounded cleanup; retain independently valid historical display metadata. |
| Session disconnect | Revoke runtime bindings and authority; preserve open offline artifacts. |
| Helper restart | Discard unfinished work and disposable helper state; preserve valid frontend snapshots/evidence. |
| Origin-path mutation | Report changed origin; never retarget retained content. Replacement requires explicit reopen. |
| Backing eviction | Reclaim eligible closed backing without destroying independent historical display metadata. |
| Runtime DSO unload | Invalidate instance-dependent evidence/installations independently of artifact lifetime. |

### Debug companions

Discovery is explicit during Open or later attachment. Search never initiates
filesystem discovery, admission, network activity or debuginfod. Support bounded,
documented local GNU debuglink/build-ID locations and configured roots. Validate
relevant relationships, including complete-file CRC32 where applicable.
The initial local candidate policy covers the debuglink basename beside the
primary, its `.debug/` sibling directory and the corresponding directory under
configured debug roots; build-ID candidates use `.build-id/<first-byte-hex>/<remaining-hex>.debug`
under those roots. Validate names and candidate paths before access; no recursive
filesystem crawl or guessed network fallback. Bound candidates, root traversal
and work within admission/scheduling budgets, reporting exhaustion explicitly.

Primary and companion keep independent identities, acquisition evidence, origins
and accounting. A validated relationship never merges their physical records.
If companion admission fails after primary admission, retain the primary and
report that failure precisely. Newly committed DWARF searches include selected
primary and companion inventories by default, with explicit origin narrowing.
Attachment changes the relevant context revision; existing queries never
silently acquire the new inventory.

### Companion metadata foundation (SE08, partial)

`crc32` implements the reflected IEEE CRC-32 profile used by GNU debuglink,
independently of artifact management and IPC. It hashes complete retained file
bytes in updates of at most 64 KiB. Finalization requires the exact expected
extent and occurs once; invalid input or length failure poisons the stream and
cannot publish a prefix checksum. This is neither RSP `qCRC` nor a security or
artifact-identity primitive. The format follows the
[GNU separate-debug-file specification](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Separate-Debug-Files.html).

`companion_metadata` interprets a selected complete `.gnu_debuglink` section and
selected ELF note sections. Each request retains backing and physical section
coordinates, target byte order and exact scope extent. The caller establishes
section roles, uncompressed framing and content leases; these pure components
perform no discovery, allocation, file access or helper dispatch. State and full
name/ID buffer capacities belong to the caller's existing accounts. No production
capacity defaults or new runtime dependency are introduced.

Debuglink decoding retains the full basename and the four-byte checksum's exact
section offset. Padding is opaque, and the checksum uses target byte order.
Empty names, missing terminators, wrong extent and trailing bytes are malformed.
Well-framed names outside the initial usable POSIX-basename profile—dot/dot-dot,
slash, CR or LF—remain explicitly unsupported after complete framing. They are
never shortened into another name or treated as missing companions. Buffer
exhaustion reports resource failure with no usable prefix.

Build-ID decoding frames the entire selected note section in slices of at most
256 bytes. An explicitly established 4- or 8-byte note-alignment profile is
required; ELF class alone does not choose GNU note layout. Headers and alignment
arithmetic are checked against the selected extent, with null-terminated owner
names and opaque descriptor/padding bytes. Exact owner `GNU\0` and type 3 select
a nonempty opaque ID. No SHA-1/UUID length or algorithm is inferred. Other framed
note types are skipped; unsupported alignment is never guessed. See
[ELF note framing](https://gabi.xinuos.com/elf/08-pheader.html#note-sections).

All notes must finish before a result is available. Duplicate GNU IDs conflict
even when their bytes agree; a malformed later note withdraws the candidate.
Absence covers only the examined section, not unexamined sections, program
headers or the whole artifact. Later inventory/relationship construction must
retain those scopes independently and reconcile all selected occurrences.
Neither matching IDs nor CRCs merge physical records, validate unrelated DWARF,
establish source/runtime correspondence or authorize any live action.

The next foundation composes these selected metadata decoders into bounded
[local candidate and retained-inventory operations](#companion-discovery-and-relationship-foundation-se08-partial).
Neither foundation activates companion loading in the existing frontend or changes
Search behavior.

### Companion discovery and relationship foundation (SE08, partial)

`companion_paths` produces explicit local candidates from a captured absolute
primary origin, a complete debuglink basename, opaque build-ID bytes and an
ordered list of absolute debug roots. It validates all path inputs before yielding
the first candidate. The order is beside the primary, its `.debug/` directory,
mirrored primary directories under each root, then each root's build-ID location.
Build-ID hex is lowercase, with the first byte forming the directory. No build-ID
algorithm or fixed digest length is assumed; a one-byte ID produces an empty
hex remainder followed by `.debug`.

Candidate ordinals, route and root index remain distinct even for duplicate
paths. The iterator preserves internal separators, dot components, symlink
spelling, spaces and non-ASCII bytes; it joins boundary separators without
canonicalizing paths. Roots select candidate locations, not a filesystem sandbox:
normal OS path resolution may follow symlinks or dot components. There is no
recursive scan, environment/tilde expansion, implicit working-directory anchor,
network fallback or debuginfod request. Resource failure never yields a truncated
path. Earlier complete candidates do not establish completion after a later
failure, and no candidate proves that a file exists or is an eligible companion.

The current component/schema bounds are fixed upper representations, not
startup defaults or preallocated storage:

| Representation | Bound | Enforcement and failure |
|---|---:|---|
| Each input/output POSIX path, including terminator | 4,096 bytes | Path iterator; resource failure without an actionable prefix |
| Complete opaque build ID | 4,096 bytes | Scanner, receipt codec and path request; resource failure/invalid receipt |
| Configured roots per captured request | 32 | Path iterator admission; resource failure |
| Candidate ordinals | At most 66 | Derived from two beside-primary routes and two routes per root |
| Inventory receipt | 96-byte prefix plus complete name and ID, at most 8,287 bytes | Encoder/decoder require exact framing; failure publishes nothing |

Caller capacities can be smaller and fail explicitly. Hex expansion of a valid
ID can exceed the path bound; it is never shortened or silently skipped. The
existing configurable helper decoder, IPC, construction and admission accounts
remain authoritative budgets. Decoder requests require a positive explicit
allowance; the [measured metadata capacities](#measured-metadata-capacities) supply the composed defaults.

Each generated path is submitted explicitly through the existing supervised
`ACQUIRE` operation. Its full logical reservation precedes growth, independently
of the primary's retained charge. Missing, inaccessible, unsupported, malformed or
exhausted candidates are separate reported failures; none closes the primary or
implicitly tries another origin. The attachment coordinator owns each explicitly
selected attempt; selecting another candidate is a separate caller decision. The path iterator itself performs
no I/O, admission or helper scheduling.

`companion_scan` builds a complete native section directory over pinned frozen
backing, examines every `SHT_NOTE` section, recognizes `.gnu_debuglink` through its
validated full section name, and computes the complete retained file's CRC32.
The protected reader checks exact backing identity/extent and descriptor
properties. It retains the existing acquisition ownership invariant rather than
claiming descriptor checks prove absence of writers or source coherence.
Construction, all reader windows, section arrays, metadata buffers and candidate
receipts are charged before ownership is acquired. Cancellation destroys private
construction without deleting backing or publishing a partial inventory.

Duplicate debuglink sections or GNU IDs conflict even when equal, including IDs
in separate note sections. Late malformed metadata, unsupported note alignment,
compressed notes, read failure or exhausted capacity prevents a receipt. Notes
use the established 4/8-byte alignment profiles independently of ELF class.
Absent/compressed section-name coverage leaves debuglink presence unknown.
Build-ID presence/absence covers the complete section inventory, not unexamined
program-header-only notes. Missing required evidence remains unavailable; it is
not supplied by guessed section names or an unrelated digest.

The private `COMPANION_INSPECT` helper operation accepts exact namespace/slot and
backing keys, extent and explicit basename/ID capacities. It opens only protected
retained storage; a disabled decoder allowance rejects before filesystem access.
Its versioned receipt uses explicit big-endian fields and complete raw name/ID
bytes. Frontend decoding validates exact lengths, encodings and consistent
presence/coordinates before borrowing spans. Request identity, consumer/context
revisions, process generation and retirement remain the enclosing caller's
responsibility; a valid frame alone does not validate its metadata claim.

Result serialization reserves temporary IPC storage independently of the decoder
receipt and wire-owned copy, including their concurrent peak. Allocation or send
failure publishes an explicit failure through the existing bounded control path.
It does not turn an oversized result into an empty success or stall forever.
Independent valid receipts and the GDB session remain unaffected.

`companion_relation` compares validated inventories without I/O or mutation. The
initial linked-ELF profile requires equal class, byte order, machine, object type,
ELF flags, OS ABI and ABI version. A debuglink relationship requires the primary's
complete link metadata and a matching complete candidate CRC. A build-ID
relationship requires both nonempty IDs to agree. If both IDs are present, a
conflict rejects either route even when the CRC matches. Missing ID evidence
remains acceptable for the legacy CRC route; that does not assert an ID match.
Header mismatch, unsupported profile, missing evidence and CRC/ID mismatch remain
separate outcomes. No program-interpreter, unrelated DWARF, source or runtime
validity follows from this metadata relationship.

Receipts retain independent physical backing/section/note coordinates. Matching
metadata cannot merge records or bypass full logical admission charges. The
[attachment owner](#companion-attachment-and-lifetime-foundation-se08) composes
these scoped receipts into independently retained relationship evidence. The
existing frontend performs no automatic companion discovery or target access.

### Companion attachment and lifetime foundation (SE08)

`companion` owns frontend inspection tickets, immutable metadata facts,
relationships and direct inventory captures. `companion_load` coordinates one
explicitly selected candidate through acquisition, inspection, relationship
validation and publication. These are internal components driven by the caller;
they introduce no public SDK, automatic loading, Symbols UI or Search request.
SE09 consumes inventory captures; SE11 supplies the explicit user workflow.

The initial profile selects one GNU companion per primary context. An installed
relationship cannot be silently replaced: detach it explicitly before selecting
another. Other primaries and independently opened artifacts remain independent.
Inventory is direct, never recursive. Neither an equal pathname nor a matching
CRC/build ID merges physical definitions, contexts or backing.

Before dispatching inspection, the owner reserves a fact slot and pins exact
retained content. Its plan captures the complete work identity, helper process
generation, context/inventory revision, content revision and actual backing
slot/key/extent. Proven backing sharing can make the slot differ from the open
context identity. An origin copy survives context closure for cleanup/evidence
ownership; it is never reopened to reconstruct a fact.

A complete validated helper result and matching worker-release or reap proof are
both required before finishing a ticket. Confirmed helper nonadmission also
permits finishing it as a failure. Wrong identities/generations consume nothing.
A matching final outcome consumes the ticket; a malformed receipt, wrong backing,
stale revision, allocation failure or cancellation publishes no fact. Successful
facts retain their own accounted receipt bytes, origins and content lease.
Helper replacement and disposable-cache eviction cannot revoke independently
valid evidence. Backing withdrawal, context closure and explicit scoped metadata
withdrawal make dependent facts unavailable; withdrawal never reactivates them.

Content evidence and membership eligibility are separate. Attaching or detaching
advances the primary's inventory revision without invalidating its unchanged
content metadata. Existing strict artifact leases continue to reject a changed
inventory revision. The weaker content-current predicate grants no query,
location, runtime-mapping or access permission.

The candidate coordinator allocates its owner, primary lease and relationship
slot before preparing an independently charged artifact context. It copies the
complete candidate origin and protected namespace spelling/key. Planning a job
performs no I/O or helper submission. The caller submits that exact plan and
records each acquisition offer before authorizing any growth. Failed reservation
or a late/stale offer requires cancellation and retirement without a grant.
A successful retained raw copy establishes only artifact ownership; the later
inspection and relationship check establish their separate claims. The candidate
context remains private to the coordinator until attachment commits. It is not
an independently opened artifact for All Open Artifacts scope capture.

Publication is one allocation-free frontend step after rechecking the captured
primary revision, both facts and the selected relationship route. Only then does
the primary revision advance and the reserved relationship become installed.
Until that step, the previous scope remains eligible. Failure leaves the primary
open, reports the exact failure/relationship reason, and retires only the private
candidate. There is no implicit fallback, rescan, helper restart or target access.

Cancellation and closure cannot erase an outstanding job. The coordinator exposes
the need to cancel, retains its exact ownership until worker release/reap, then
plans bounded helper cleanup. It closes a published candidate and begins cache
eviction, or abandons unpublished staging. Exact known keys select removal;
unoffered staging uses the existing empty-slot cleanup operation. Failed cleanup
blocks destruction, preserves all remaining charges and records cleanup failure
separately from the original failure. Retry is explicit. Releasing primary leases
after job retirement does not wait for physical candidate cleanup.

A new inventory capture includes primary and selected companion by default, with
explicit primary-only or companion-only narrowing. Companion-only without an
attachment is a valid empty inventory which still captures the primary revision.
Each member retains exact context, content, backing and provenance; companion
members also retain relationship identity. Allocation failure publishes no
partial capture. Invalid attached evidence fails combined/companion capture
rather than silently shrinking it. Primary-only capture does not depend on an
unrelated GNU relationship claim; its DWARF validation remains a separate duty.

Captures never acquire later attachments. Attach/detach, relevant context closure,
backing withdrawal or supporting fact withdrawal makes a dependent capture
non-advanceable immediately. Its original count does not change; stale captures
cannot return actionable members. Retaining historical bounded display data is
the later publication owner's responsibility, not permission to reuse a capture.
Reopening an origin creates a new context and cannot reactivate old captures.

Detach closes only the relationship-owned companion context and returns exact
retired context/content/relationship identities to the artifact-cache owner.
Closing or withdrawing supporting evidence already revokes eligibility; bounded
collection subsequently visits at most one relationship per call to release
invalid installed ownership. Pending candidates stay owned by their coordinator.
Returned cache obligations must be retained until explicit eviction and confirmed
supervised cleanup. Query leases can delay eviction; deletion and charge release
never follow merely from detach, cancellation or helper reap.

All ownership is reserved and charged before allocation: persistent metadata facts
to shared evidence, coordinator/inspection state to temporary construction, and
relationship maps, scope captures and artifact leases to frontend storage. The
subsidiary accounts remain within the aggregate frontend account. Simultaneous
old/candidate facts and captures are charged separately; shared facts are charged
once. Capacities for facts, inspections, attachments and captures are required
positive settings, allocated on demand. Inspection capacity cannot exceed the
existing helper-job ceiling. Lookup/insert/remove use fixed-depth identity maps;
collection does not scan the entire registry. Exhaustion preserves accepted
relationships/captures. Composed production defaults follow the
[resource policy](#measured-metadata-capacities); test capacities are not production policy.

## Formats and semantic coverage

Initial foundations require linked ELF32/ELF64, independently handled target
byte order and address widths, DWARF 4–5, DWARF32/DWARF64 and mixed-format
artifacts. Decode all applicable standard attribute-form encodings with bounded
structure. Include non-split compilation, partial and type units, including
DWARF 4 `.debug_types`, required cross-unit relationships and explicit missing
or conflicting dependency outcomes. Native line tables **versions 2–5** are
required before F07 acceptance.

Structural decoding does not imply semantic support or location evaluation.
Never guess or skip an unknown encoding whose boundary cannot be determined.
Safely framed unsupported constructs produce coverage limitations; malformed
supported data fails and withdraws dependent facts. Deferred format extensions
remain separate gates in the decision ledger.

Initial F07 searches cover supported function definitions and nonlocal data,
including file statics and supported C++ methods. DWARF is the default provenance;
ELF symbol-table discovery is explicit. Declarations are opt-in. TLS remains
discoverable metadata with unsupported runtime actions. Concrete inline instances
appear through explicit bounded details. There is no Types search category,
general C++ semantic analyzer or unrestricted expression evaluator.

Qualified C++ names and the agreed signature subset come from validated metadata.
Retain raw linkage names and complete/partial signature status. SE06 must document
the supported signature grammar and its partial cases before acceptance; this
plan does not claim a complete C++ type renderer. A descriptive signature or
matching linkage name never proves a GDB expression selects the intended record.


### Descriptive type recipes (SE06, partial)

The initial type-recipe profile is a description of selected metadata. Its grammar
is shown below as notation for the structured recipe, not an expression language
or a promised textual rendering:

```text
type := base(name) | alias(name) | record(name) | enumeration(name)
      | pointer(type) | lvalue_reference(type) | rvalue_reference(type)
      | const(type) | volatile(type) | restrict(type)
```

`name` is a complete validated qualified metadata name. Records preserve their
original class/structure/union tag and physical identity. Named records and
aliases are opaque leaves: their layouts, members and underlying alias types
are outside this description. Modifier order is preserved; no source-language
type normalization or canonical equivalence is inferred.

Complete means complete within this grammar. Arrays, subroutine/member-pointer
shapes, unspecified types and other unsupported constructors have explicit
partial terminals. Missing modifier types remain partial; absence does not
supply a guessed void pointee. Several distinct resolved physical targets remain
explicit alternatives rather than an arbitrarily selected type. Every supporting
graph and reference owner remains available with that partial description.

Recognized non-type targets are malformed rather than unsupported constructors.
Malformed supported facts, dependency failure, unavailable names, exhausted
resources and unresolvable modifier cycles do not expose a successful recipe
prefix. Named recursive records terminate at their opaque name without walking
layout, while modifier-chain cycles fail. Caller-owned capacity and outer-job
deadlines bound construction; composed defaults follow the [resource policy](#measured-metadata-capacities).

This does not add a Types search category or prove storage size, scalar encoding,
a valid C/C++ declarator, ABI correspondence, object footprint, runtime binding
or access permission. [Callable recipes](#descriptive-callable-recipes-se06)
define parameter reconciliation, implicit objects, method qualifiers, returns
and complete/partial status separately from this type grammar.


### Callable parameter sources (SE06, partial)

The initial source-inventory profile selects an exact physical parameter list
from a completed callable graph and its validated parameter correspondences.
It does not construct a language-level prototype. Each callable's independent
inventory and every relationship remain available; selection neither merges
records nor concatenates lists.

An origin-bearing instance uses the source selected through its abstract-origin
relationship, because concrete children may be omitted. A non-reduced
specification inventory is preferred over a local inventory. An enclosing class,
structure or union with `DW_AT_signature` makes its member inventory potentially
reduced, whether or not the producer retained children. Such a declaration
cannot independently establish the source list in this profile. A non-origin
subprogram may instead use its own inventory when its specification supplies
only a potentially reduced inventory. A concrete-inline record never supplies
its own source list. Distinct preferred physical sources remain alternatives;
equal names, parameter positions or apparent types do not resolve them.

The complete selected direct-child scope is examined. Standard type definitions,
lexical blocks, nested callables, variables, labels, template type/value
parameters and imported module/unit records do not add source formals. Unknown
child constructs, including vendor formal-parameter packs, leave explicit
coverage limitations. Standard tag meanings introduced in DWARF 5 are not
assumed for DWARF 4 extension tags. The original child coordinates remain
available. More than one unspecified-parameters marker, or a formal following
that marker, is a conflicting list; no successful selection view is exposed.

Every formal in a captured inventory that selects another inventory needs an
explicit validated correspondence to that selected source. Missing links remain
partial, including those in intermediate callable records when the concrete
root omitted all children. Source parameters omitted from a concrete instance
remain in the selected source list. No positional correspondence is invented.

READY means this inventory-selection profile completed without a partial reason.
It proves neither an empty C prototype nor source-language applicability,
artificial-parameter handling, implicit-object identity, method qualifiers,
return semantics or complete type descriptions. Those are subsequent callable
recipe obligations. A PARTIAL view retains the selected inventory when unique,
or no selected inventory when unavailable/ambiguous, together with exact
supporting scopes and reasons. Malformed required signature attributes,
conflicting lists, unavailable dependencies, resource failure and invalid
captured contexts do not expose a successful prefix. Physical inventories and
otherwise independent metadata retain their own validity.


### Descriptive callable recipes (SE06)

The initial callable grammar combines a complete qualified metadata name, a
selected physical source inventory, the existing type-recipe grammar and scoped
language/flag/reference evidence:

```text
callable := name return_description ordered_parameters member_description
return_description := type | no_recorded_return_type | partial
parameter := explicit(type) | object(type) | artificial(type) | unspecified
member_description := ordinary | static_member | instance_member(cv, ref) | partial
```

This is structured metadata, not a C/C++ declarator, expression, type-equivalence
proof or ABI description. Every type, parameter, object-pointer owner and source
inventory retains its physical provenance. The initial language profile is the
existing explicit C/C++ language-code set. Unsupported or inconsistent language
coverage remains partial, without interpreting an unchecked parameter prefix.

Return types are resolved from the selected callable's inherited type owners,
so a definition's deduced return type can override a declaration's unspecified
auto type. Complete inherited absence is recorded as `no_recorded_return_type`;
it does not choose between C++ void, constructor or destructor syntax. Missing
formal-parameter types remain partial. Distinct physical type targets remain
alternatives even when their names look equal. Unsupported type constructors or
unavailable type names retain partial type status; malformed metadata, missing
required dependencies and exhausted resources do not become a successful prefix.

Parameters retain source order, including unspecified markers and every
artificial parameter. The object pointer must resolve to an exact formal in the
captured inventories and map through explicit parameter correspondences to the
selected source list. All object-pointer owners must agree on that mapped
formal. Only that formal with validated artificial presence receives the object
role; no spelling or position identifies it. Other artificial arguments remain
visible and make the source description partial. No parameter is removed from
the structured result.

Member classification examines every captured lexical-context derivation.
Supported C++ class/structure/union contexts, an exact object formal and its
artificial evidence establish the instance profile. Complete object-pointer
absence in that context supports the static profile only without unexplained
artificial arguments. Mixed or unsupported contexts remain partial. Object cv
comes from a supported pointer-to-record recipe: qualifiers on the pointer
object do not become method qualifiers, while const/volatile on its pointee do.
Every containing-class derivation must match a physical node in the pointee's
validated relationship graph. Opaque aliases, unsupported pointer shapes,
restrict-qualified pointees and unresolved class correspondence remain partial.
Names do not establish class correspondence, including across type-unit signatures.

Both lvalue- and rvalue-reference qualifier presence is a conflict. DWARF 5
absence can establish an unqualified supported instance method. DWARF 4
qualifier facts are retained, but the instance description remains partial for
that version's extension profile; absence is not a completeness proof. C
prototype completeness requires validated prototyped presence, including for an
empty parameter list. These limits preserve useful discovery without claiming
universal compiler or source-language support.

A completed recipe is immutable borrowed metadata until discard. Wrong child
identity/context preserves the pending request. Failed candidates expose no
successful view; partial results distinguish supported facts, unsupported
coverage and unexamined fields explicitly. No rendering, discovery, target
access, expression selection or frontend publication follows from completion.

### Concrete-inline details (SE06)

An explicit complete supported unit supplies a bounded physical inventory of
`DW_TAG_inlined_subroutine` records, including nested instances, in DIE order.
Each entry retains its exact identity, immediate physical parent and parent tag,
completed relationship graph and direct `DW_AT_call_file`, `DW_AT_call_line`
and `DW_AT_call_column` selections. Distinct instances remain distinct even when
their origins, names or coordinates agree. Declaration coordinates are not
substituted for call-site coordinates, and names never associate instances.

The caller supplies completed graphs rooted at the exact requested instances,
including required cross-unit dependencies. Graph nodes, source views and
abbreviation dependencies remain pinned through discard. Wrong record or root
context preserves the pending request. Missing dependencies, malformed metadata,
conflicting/cyclic relationships and exhausted construction capacity expose no
successful inventory prefix. Diagnostics retain the failed instance and available
child provenance. Absence of a direct origin remains an explicit partial entry;
it cannot be associated with a definition by spelling or proximity.

Direct call-site constants support nonnegative standard constant forms through
the existing bounded decoder, including DWARF 5 abbreviation implicit constants.
Each field distinguishes found, absent and safely framed unsupported values.
Found zero remains zero, and full-width values are never truncated. Duplicate
fields conflict even when values agree. An unsupported coordinate retains its
raw physical selection and makes the inventory partial. Malformed supported
coordinates fail the inventory.

File indexes and zero/sentinel meanings are interpreted only with the relevant
line-table version and dependencies under SE07. This inventory neither resolves
source paths nor establishes executable ranges, standalone entry points, runtime
locations or action authority. Consumers may inspect the retained graph to follow
validated physical relationships; the inventory introduces no semantic identity
merging, artifact-wide index or implicit enumeration of other units.

Caller-owned stationary state and the entire arena capacity require accounting;
every retained graph and source dependency has its own owner. Each step performs
at most 256 bounded tree, graph-node or constant-decoder actions. No allocation,
I/O, recursion or discovery occurs in the core. Outer jobs own revisions,
consumer interests, cancellation and deadlines. A complete borrowed unit
inventory is not frontend publication. Multi-unit search coverage, reusable
indexes and result windows are composed by SE09; SE11 supplies explicit UI details.
Composed capacities follow the [resource policy](#measured-metadata-capacities).

### Line-program foundation (SE07, partial)

The initial line decoder separates the fixed header/opcode table from the
variable directory/file prologue and from numeric program execution. Line-table
versions 2–5, DWARF32/DWARF64 and target byte order are independent dimensions.
The fixed prefix retains exact contribution, variable-prologue and program
boundaries; it does not validate file entries or establish a CU association.
For versions 2–4 the associated CU supplies address width explicitly. Version 5
carries its own width, which must agree with the execution request. Numeric
widths of 1, 2, 4 and 8 bytes are supported; segmented and wider addressing are
explicitly unsupported, with no host-width fallback.

The streaming machine retains addresses, VLIW operation indexes, raw file indexes,
line/column, statement/basic-block/prologue/epilogue flags, ISA, discriminator,
sequence identity and instruction provenance. Its file register starts at 1,
including version 5, as specified in
[DWARF 5 Table 6.4](https://dwarfstd.org/doc/DWARF5.pdf).
The [change to initial file 0](https://dwarfstd.org/issues/210713.1.html) belongs
to DWARF 6; it is not silently applied to older tables. File-table and declaration
index rules remain distinct from the numeric machine and are described below.
Any nonzero `default_is_stmt` byte denotes true.

Checked arithmetic rejects address/line underflow or overflow and decreasing
emitted operation pointers within a sequence. Equal pointers remain distinct
rows, and separate sequences can restart at lower addresses. Sequence-end rows
remain explicit exclusive endpoints; their other source fields are not usable
as ordinary source rows. Line zero remains an unattributed line, not line one.
No instruction-set meaning or executable/function-entry claim follows from
numeric row flags alone.

Legacy `define_file` instructions retain bounded raw name spans and numeric
directory/time/size metadata in a separate event inventory. Events do not invent
file indexes before the initial file table is validated. Version 5's deprecated
`define_file`, unknown framed opcodes and unrepresentable numeric operands remain
explicitly unsupported. Unknown instructions never produce a supposedly complete
matrix after being silently ignored. Malformed framing, invalid supported
operands, unterminated sequences and exhausted row/file capacity expose no
successful view.

Each feed examines at most 256 bytes and stops at the exact contribution end.
Complete views require the whole supplied program to finish. State and full
caller-owned array capacities require accounting; composed defaults follow the
[resource policy](#measured-metadata-capacities),
allocation, I/O or callbacks in the decoder. Source bytes and all prologue/CU
evidence remain separately pinned by the caller. Discard affects neither caller
arrays nor independent frontend publications. Outer jobs own request identity,
revisions, consumer interests, cancellation and deadlines. The
[Source preparation layer](#source-preparation-and-byte-correspondence-se07) composes
file, line and code metadata; SE09 supplies frontend publication and SE11 supplies
UI integration. Composed sizing follows the [resource policy](#measured-metadata-capacities).

#### Directory and file prologues

`line_files` decodes the complete variable prologue into caller-owned entry and
field arenas. Versions 2–4 retain NUL-terminated directory/file inventories and
the file's directory index, timestamp and size. Version 5 retains the encoded
content/form schema and counted entries, including raw MD5 spans. Initial
version 2–4 indexes begin at 1; version 5 indexes begin at 0. The implicit legacy
compilation directory at index 0 is not fabricated as an encoded entry. Duplicate
names and identical metadata remain separate physical records.

Each field retains its section-relative start, content code, decoded form and
raw payload coordinates. The payload offset is relative to the field start;
DIE attribute views instead contain adjusted section-relative payload offsets.
Inline strings remain spans. `strp` and `line_strp` remain explicit dependencies
on the selected same-content string section. Supplementary/indexed path forms
retain their framing with unsupported coverage; this does not admit split or
supplementary artifacts. Supported standard content/form pairings follow DWARF 5
Section 6.2.4.1. Repeated standard content codes are conflicts; repeated vendor
codes remain distinct schema fields. Safely framed unknown content is preserved
with partial coverage. Unframeable encodings are unsupported, never guessed.

Each feed performs at most 256 byte, field or schema actions, including bounded
schema-conflict checks. It can advance internal work without consuming input;
the progress counter distinguishes this from waiting for bytes. Complete or
partial views require exact prologue consumption. Malformed data, schema
conflicts, unsupported framing, incomplete EOF or exhausted entry/field capacity
expose no successful prefix. The on-wire schema count is bounded by its ubyte
encoding; it is not a production memory-capacity default. State, schemas, full
arenas and pinned source/evidence require caller accounting and lifetime control.
No full path/string copies, allocation, I/O or local source access occur here.

MD5, timestamp and size are recorded metadata. Decoding them neither verifies
the displayed source bytes nor authorizes local-path resolution. Directory-index
interpretation, compilation-directory selection, path mapping and source
correspondence require separate evidence; raw fields cannot become actionable
paths merely by concatenating them.

#### Explicit unit references

`line_reference` examines the complete direct root `DW_AT_stmt_list` scope of
one selected, structurally validated unit. It checks matching backing, unit,
abbreviation context and root coordinates, preserving the attribute's physical
provenance and the associated CU header. It distinguishes absence, duplicate
attributes and malformed supported values. Equal duplicates remain conflicts;
no inherited/name-based fallback supplies a missing reference. Lookup examines
at most 256 attributes per step and retains no successful candidate before the
whole root scope has been examined.

A found `sec_offset` is an unresolved section-relative dependency. The consumer
must explicitly select the same-content uncompressed line section, prove the
referenced contribution boundary, validate its prologue/program and retain all
supporting scopes. It must not accept an arbitrary interior offset merely
because bytes there resemble a header. CU address width remains independent of
line-table version and offset format. These components grant no executable-range,
runtime-mapping, source-file correspondence or action authority. Composed Source
preparation and durable frontend evidence ownership remain subsequent work.

### Code-range foundation (SE07, partial)

The allocation/I/O-free range components decode uncompressed, non-split DWARF 4
`.debug_ranges` lists and all eight standard DWARF 5 `.debug_rnglists` record
kinds. Address widths 1/2/4/8 and target byte order remain independent of the
DWARF32/64 offset representation. Segmented and wider numeric addressing remain
explicitly unsupported. These are artifact-address metadata, not executable
instruction boundaries, standalone entries, runtime mappings or access authority.

`indexed_tables` decodes the fixed version-5 `.debug_addr` and `.debug_rnglists`
contribution prefixes in at most 20 bytes. It validates array framing and checked
entry offsets without loading an entire table. Address entries and range-offset
entries retain distinct kinds. Range offsets are relative to the beginning of
the offset array, not the contribution start. A selected range-offset entry must
point into the list area, but that check does not prove a physical list boundary.
Nonzero unsupported address/selector widths can retain header framing without
numeric interpretation. Entry decoding inspects at most eight bytes.

The caller explicitly establishes section roles, frozen-content ownership,
contribution/list boundaries, CU association, relocation applicability and the
exact `addr_base`/`rnglists_base` relationships. A plausible interior header or
list is insufficient. These primitives do not discover sections, inherit missing
bases or select an address table automatically. The
[table inventory and binding components](#indexed-table-association-se07-partial)
establish explicit contribution/base relationships. The
[boundary index and location composer](#code-location-composition-se07-partial)
now provide structural list scopes and resolved metadata; composed Source evidence
remains separate work. Direct DIE
attributes have their own [interpretation contract](#direct-code-attributes-se07-partial).

The list machine retains every encoded record in physical order, with exact
record/operand spans, original numeric operands and any supplied indexed-address
values. Legacy base-selection and end records retain both encoded operands;
their normalized kinds do not invent an on-wire opcode. Intervals retain their
source record ordinal and applicable base provenance. An absent initial CU base
is distinct from a validated zero base. Relative entries require an established
applicable base; explicit base records change only their own list. Checked
arithmetic rejects underflow/reversed bounds, overflow and values outside the
supported target address width. No reserved-address behavior from DWARF 6 is
silently applied to older formats.

An indexed address operand pauses with an explicit request against the captured
address-table header. Supply must match the exact requested index, entry offset
and unchanged header. An incorrect supply preserves the request; an unavailable
dependency fails explicitly. Resolution performs no filesystem/debugger work.
The outer operation retains the corresponding physical section, CU attribute,
content and context evidence; numeric values alone never establish those links.

End markers delimit lists without consuming adjacent-list bytes. A successful
view requires complete framing, all necessary dependencies and final interval
validation. Input ranges may be unordered. Bounded heap steps sort intervals by
begin/end/physical ordinal, followed by a bounded overlap scan. Nonempty overlap
is malformed; adjacent and zero-length intervals remain distinct. Raw records
retain their encoded order. Base and end records are never discarded merely
because they produce no interval.

Each feed performs at most 256 byte, interpretation, heap or validation actions.
It may consume no bytes while progressing internal work. Declaring EOF still
permits bounded sorting/dependency completion; incomplete framing is malformed.
Caller-owned state and full record/interval arenas require accounting and pinned
evidence. No production capacities, allocation, I/O or callbacks are introduced.
Failure, cancellation or exhaustion exposes no successful prefix. Discard releases
only decoder state; independent frontend ownership and invalidation remain with
the publication/evidence layers. Outer jobs retain revisions, interests,
cancellation checkpoints and absolute deadlines.

### Direct code attributes (SE07, partial)

`code_attributes` interprets the selected physical DIE's direct `low_pc`,
`high_pc`, `ranges`, `addr_base` and `rnglists_base` attributes. Initialization
requires a complete matching unit/tree context, including the physical root,
unit offset, abbreviation offset and retained backing. Unit and DIE indexes
are named fields in one selection. Each lookup proves uniqueness over the whole
selected DIE scope; equal duplicate values remain conflicts. Absent attributes
retain explicit complete-scope evidence. Specification/abstract-origin links
never supply inherited code addresses or bases.

Address-class values remain distinct from address indexes. High-PC constants
are nonnegative lengths, not absolute endpoints; supported forms are
`data1/2/4/8`, `udata`, nonnegative `sdata` and `implicit_const`. A direct implicit
constant requests the exact retained abbreviation table and validates its
physical owner and ordinal in bounded steps. Its numeric length and abbreviation
provenance do not replace the original zero-footprint DIE attribute. Wider
uninterpreted constants remain unsupported.

Direct numeric low/high pairs produce checked half-open artifact intervals.
Negative lengths, reversed bounds, target-width/64-bit overflow, a high PC
without a low PC, or high PC combined with a range-list attribute are malformed.
Empty intervals remain valid. A low PC alone supplies no extent; low PC combined
with a range list remains separate metadata, including the CU's explicit default
base. No first interval or numeric low PC alone authorizes an entry-point action.

Range-list section offsets and version-5 `rnglistx` indexes remain distinct
unresolved dependencies. Version-5 CU table bases are explicit root attributes;
selecting a child does not silently fetch or inherit them. Completion of these
metadata facts does not establish an indexed address, contribution association,
list boundary, relocation applicability or executable storage. Consumers must
retain exact root/base, table, section and complete-list evidence independently.
The existing table/list primitives do not acquire those relationships by receiving
a plausible numeric offset.

The complete view preserves each field's physical selection, original attribute,
normalized kind/value and any separate abbreviation provenance. It marks an
interval available only for a fully direct numeric pair. Each step inspects at
most 256 attributes or abbreviation entries. State and pinned dependencies are
caller-owned/accounted; the component introduces no allocations, I/O, production
capacity defaults or debugger commands. Failure exposes no completed view.
Source paths/correspondence, composed code-location preparation, publication,
runtime mapping and action authorization retain their separate gates.

### Indexed-table association (SE07, partial)

`tables` constructs a complete sequential header inventory for one explicitly
classified, retained `.debug_addr` or `.debug_rnglists` section. Two bounded
passes count/reserve and populate exact contribution records. Each record retains
its physical offset and checked extent; supported headers also retain the exact
entries/list offsets and independent offset/address widths. The constructor
performs no I/O. State, reader scratch and array capacity use the caller's
construction account; no production capacity default or full-file buffer is
introduced.

A safely framed unknown version remains an opaque contribution with explicit
unsupported coverage. Version decoding precedes version-5 layout requirements:
an unknown version with only a complete version field is unsupported, whereas
the same truncated version-5 header is malformed. Unknown bodies are not parsed
using a guessed layout. Nonzero numeric widths/selectors can retain header
framing without establishing numeric support. Malformed required framing or
resource/read failure exposes no completed inventory. Even an empty selected
section requires exact retained-descriptor checks.

Binding takes a complete direct code-root view and a complete table inventory
over the same retained backing. It requires the selected `addr_base` or
`rnglists_base` to equal an actual entries-array start, not an interior address
or plausible header. Missing bases report dependency; no zero/first-table default
is supplied. Each step examines at most 256 contributions and exposes no candidate
before completing its scope. A base within an opaque contribution remains
unsupported; an unmatched base in the fully examined supported scope is malformed.
Selected address width must agree with the CU. The table's own offset format
remains authoritative; it is not inferred from the CU or another contribution.

Empty contributions remain real records. Their entries offset can coincide with
the next contribution's header, so ordinary containing-range lookup cannot replace
exact entries-offset comparison. Equal raw attribute values have already retained
their physical uniqueness/conflict evidence in the direct code interpreter.
Binding preserves that exact base fact, unit context, table record and physical
section/contribution selection; it does not merge CUs sharing a table.

The entry reader selects one checked index from a found binding and the same
retained directory/backing. Construction performs no I/O. Bounded reader steps
revalidate the exact protected read-only descriptor and return only a complete
numeric entry with its captured binding. Unsupported widths/selectors remain
explicitly unavailable. Wrong/out-of-range requests allocate nothing; reservation,
allocation, integrity and read failures expose no successful prefix. Cancellation
retires owned state/scratch without closing a borrowed descriptor or granting a
retry. The outer owner pins all dependencies, revisions, interests and deadlines.

Header inventory does not validate every entry or list body. A decoded range
offset must still reach an independently proved list boundary and a completely
validated list before it supports a code-location claim. Address values remain
artifact metadata; source correspondence, executable storage, runtime mapping,
action authorization and frontend evidence ownership remain separate contracts.

### Code-location composition (SE07, partial)

`range_index` frames an explicitly selected range-list scope without interpreting
addresses. It retains each encoded entry's exact start/end and the terminating
list end. Every entry boundary can be selected independently, including an empty
end-entry suffix; starting there never inherits an omitted base-selection entry.
Operand-interior and scope-end offsets cannot become list starts. DWARF 5
end-of-list padding remains distinct empty entries. A DWARF 5 scope is exactly one
proved contribution's list area. A DWARF 4 scope requires an independently
established start and CU address width; the section has no header establishing a
single width for unrelated CUs. Neither decoder guesses that missing evidence.

All eight standard DWARF 5 encodings and legacy fixed pairs retain structural
framing. Terminated LEB values wider than 64 bits, nonstandard nonzero address
widths and segmented fixed operands can be framed without claiming numeric
support. Unknown opcodes have no guessed size and make the selected scope
unsupported. Missing operands/end markers are malformed. The complete scope must
finish before a boundary view is available; a valid earlier list cannot leak out
of a later failed scope. Byte inspection, record handling and backward linking
of terminating offsets each count toward the 256-action service bound. Large
lists need several slices even after all input bytes have arrived.

`code_locations` composes complete direct code/root views with selected table
entries. Exact unit/root identity, backing, base-attribute coordinates, table
selection and entry offsets must agree. It resolves supported indexed PCs,
checks high-PC endpoint/length arithmetic at the CU address width, and preserves
low-only locations separately from intervals. Root low-PC absence remains an
absent CU base; a validated zero remains available. Required missing entries are
dependencies, incompatible supplied identities are invalid, and impossible
numeric intervals are malformed. No bare-name or first-table fallback exists.

For range references, the composer combines a resolved direct offset or exact
`rnglistx` entry with the complete boundary index. Version-5 index bounds must
match the supplied proved contribution; an indexed reference must select that
same table. The resulting semantic-decoder request retains the selected offset,
exact terminating end, CU base availability and validated address-table context.
The existing range machine then resolves individual indexed operands and checks
arithmetic and overlap before publishing intervals. Framing alone does not
validate those semantics. Physical section roles, retained-content leases and
relocation applicability remain explicit outer-owner obligations.

Both components perform no allocation, I/O, discovery or debugger dispatch.
Stationary state, arenas, retained input evidence and copied results belong to
the caller's accounts; no production capacity default is introduced. Output
publication remains conditional on complete success. These metadata views are
not independently owned frontend prepared-action facts. Executable-storage
classification, instruction boundaries, standalone entry points, Source-byte
correspondence, runtime mapping and access authorization require their separate
evidence. The [Source preparation layer](#source-preparation-and-byte-correspondence-se07)
composes these metadata views; frontend publication, runtime and live actions
retain their later gates.

### Source-file provenance and paths (SE07, partial)

`source_file` selects an exact file record from complete same-content line
prologue/program views and the selected unit's explicit line reference. Initial
indexes start at 1 in versions 2–4 and at 0 in version 5. A row selection retains
its ordinal and encoded file number; end-sequence rows have no usable source
file. Declaration and call file zero remain unspecified, including version 5,
rather than selecting its real file entry zero. Coordinate interpretation follows
[DWARF 5 Sections 2.14 and 3.3.8](https://dwarfstd.org/doc/DWARF5.pdf).
Inherited coordinates must use the line reference of their physical source unit,
not the consumer's unit or a matching basename.

Legacy `define_file` events append after the validated initial files. A row may
select only an event already defined before that row's instruction. Each selected
initial/event record retains the line-section identity, physical offset, unit
reference and raw file index. Directory records remain independently identified.
Numeric timestamp/size availability records field presence; encoded zero remains
unknown. A checksum is a recorded 16-byte MD5 span, not a source match.

Selected inline, `strp` and `line_strp` paths become explicit requests to the
existing bounded string reader over the retained descriptor. Inline coordinates
are adjusted from field-relative payload offsets exactly once. Missing string
sections remain dependencies; unsupported framed path forms remain unsupported.
Unsupported optional numeric fields retain partial metadata; path-reference
support stays separately reported. Field selection examines at most
256 fields/transitions per call. No string copying, filesystem discovery, source
file opening or debugger dispatch occurs in this component.

`source_path` composes fully supplied text in a POSIX byte-path profile. Absolute
file/directory names do not need unrelated relative bases. Legacy compilation
context comes from the explicit unit `comp_dir`; version 5's explicit directory
zero supplies its recorded current compilation directory. Relative compilation
context requires a captured absolute linked-image directory or an explicit
reviewed mapping. This follows the [relative-path clarification](https://dwarfstd.org/issues/210628.1.html).
Private backing paths and the frontend's current directory are never implicit
bases. A missing file-directory index remains unknown for a relative file; it is
not silently replaced by zero. Different compilation contexts remain evidence
to reconcile in Source preparation, not interchangeable strings.

Composition preserves repeated separators, dot/dot-dot components, spaces and
non-ASCII bytes. It performs no canonicalization, symlink resolution, environment
or tilde expansion. Embedded NUL/CR/LF are unavailable for a Source argument.
Other producer path conventions require an explicitly supported profile or
reviewed mapping; no host/target syntax translation is inferred.

Mappings use case-sensitive byte prefixes ending at component boundaries.
Multiple matches remain ambiguous even when destinations agree. An explicitly
selected matching rule resolves the choice; no implicit first/longest selection
occurs. The complete recorded path remains available independently of a local
candidate. Unresolved relative paths and ambiguous mappings cannot yield an
actionable local candidate. Each step examines at most 256 bytes/rules/transitions.
Caller-supplied capacities include terminators; exhaustion exposes no successful
truncated path. The existing Source consumer limit still applies at integration.

The project-owned streaming MD5 component implements [RFC 1321](https://www.rfc-editor.org/rfc/rfc1321)
for DWARF source-digest comparison. Each update accepts at most 64 KiB. Exact
complete length is required at finalization; input/length failure poisons the
stream and cannot publish a prefix digest. MD5 is not the artifact fingerprint
or a security/integrity primitive; admission continues to use SHA-256 and exact
byte comparison. A matching recorded source digest must be bound to the exact
retained displayed bytes and their revision before correspondence is claimed.
A path, timestamp, size or digest alone grants no runtime or action authority.

These components introduce no allocations, I/O, production capacity defaults or
frontend publications. State, candidate buffers, input text, rules and retained
metadata belong to their callers' existing accounts and lifetimes. The following
preparation layer composes their evidence. Offline UI and live Source actions
retain SE11 and SE15 respectively.

### Source preparation and byte correspondence (SE07)

`source_context` reconciles paths built from the exact selected file's compilation
contexts. The default is line-table directory zero for version 5, otherwise the
physical unit's `comp_dir`. A separately supplied version-5 alternative retains
that same unit root's complete `DW_AT_comp_dir` provenance. Both candidates must
come from the existing path composer over the same file/directory selection;
all string dependencies and path buffers stay retained. Readiness covers this
captured candidate inventory, without validating an unexamined root attribute.
Consumers claiming full context reconciliation must retain that attribute lookup
outcome and supply every relevant found alternative. A missing or unsupported
default context does not erase an independently supported explicit unit choice.

Automatic agreement compares complete recorded **and** local path bytes in bounded
byte-pair steps. Two different recorded contexts remain ambiguous even if mappings
lead to the same local file. Different lexical spellings are not canonicalized.
An explicit choice selects exactly one complete candidate and preserves both
provenances. Missing context remains a dependency; ambiguous mappings remain
ambiguous. Neither outcome supplies a prepared local Source path.

`constants` now also interprets direct declaration file/line/column fields using
its existing uniqueness, numeric-class and implicit-constant checks. The
`source_prepare` coordinate composer retains each original constant and physical
owner. Already selected inherited owners use their own unit's file numbering;
this layer neither traverses relationships nor chooses between owners. A mixture
of different physical units is ambiguous, even when numeric indexes agree.
Distinct owners in one validated numbering context remain separately identified.
Declaration/call file zero and line zero are absent, without a file-zero or
nearest-line fallback. Missing columns remain distinct from encoded zero.

Source preparation combines the accepted path context, complete numeric program,
exact file selection, row or declaration/call coordinates and optional resolved
code metadata. A row request selects only that physical row; a declaration/call
request preserves every matching file/line row in program order. End-sequence
and unattributed rows never become compiled locations. Legacy dynamic files are
visible only after their defining instruction. Repeated addresses, operation
indexes, discriminators and row ordinals remain distinct.

Without code evidence, preparation supports recorded Source browsing and makes
no compiled-location claim. With code evidence, rows must lie inside an explicit
nonempty half-open low/high interval or a complete semantic range-list decode.
A list must match the exact request derived from the selected code's boundary
index, CU base and address-table dependencies, including its terminating end.
Disjoint intervals remain separate; low PC alone is insufficient. No first-range
entry point, instruction-boundary, executable-storage, runtime mapping or action
permission follows from a matching artifact row. Those claims still require
their own evidence and consumer gates.

The caller supplies the full output arena and receiving consumer limits. Existing
Source requires paths shorter than `TB_CODE_PATH` (4096 bytes including the
terminator) and lines representable by its `int` selection (`INT_MAX`). Preparation
fails on an oversized path, line or unrepresentable arena capacity; it never
truncates or narrows an actionable argument. Each service call performs at most
256 row/range/transition actions. Total matching can require rows × intervals
work; cancellation and deadlines remain outer-owner obligations. The complete
selected scope must finish before its view is available. Arena exhaustion or
cancellation exposes no accepted prefix and does not alter independently owned
published results.

`source_check` binds recorded MD5 comparison to an explicitly retained immutable
raw-source snapshot: nonreused identity, revision, byte pointer, complete length
and completeness state. These are the exact bytes from which displayed text is
derived, before escaping or line-ending presentation. The owner advances revision
before changing bytes or selection and retains the old lease until pending work
detaches. Pathname/stat observations cannot replace that lease. A changed lease
makes the result unavailable; changes observed during service finalize stale.
Helper lifetime is not a source-byte revision.

Hashing processes at most 64 KiB per service call and compares only a finalized
complete digest with the validated recorded 16-byte span. Missing digests and
incomplete raw snapshots permit explicitly qualified recorded browsing, never a
verified prefix. Complete snapshots distinguish match from mismatch. A match is
limited to the recorded MD5 profile and exact retained displayed bytes; it does
not establish atomic source acquisition, artifact/runtime correspondence or access
authority. MD5 remains unsuitable as a security primitive.

The existing `src/model/code.c` loader remains GDB-driven. Its renderer output is
escaped and its source buffer may be partial after read, byte or line limits;
those states cannot supply complete correspondence evidence. Native Source
integration in SE11 must retain its own raw-byte lease, honor existing path/line
limits, mark recorded versus matching/mismatching correspondence, and withdraw
matches when that lease changes. SE15 consumes exact artifact locations only
after runtime and action-specific checks; it manages multiple installed locations
and confirms nearby-line proposals separately. These foundations perform no local
file access, target request, breakpoint mutation or execution.

All three components use caller-owned/accounted state, inputs and full-capacity
arenas; they allocate nothing and publish no frontend guarantee. Their borrowed
views are metadata preparation, not independently retained prepared-action facts
or a public ABI. SE09/10/11/12 retain publication, sizing, UI and owned-fact work.
SE07 is complete within this supported envelope, with local verification and
maintainer acceptance recorded in the
[delivery closeout](validation.md#se07-delivery-closeout--2026-11-23).

## Committed searches and result windows

Opening Symbols and editing controls perform no discovery. Search/Enter commits
the query; an explicitly committed empty query browses the selected scope.
Initial matching supports exact, prefix and substring modes, case-sensitive by
default, plus explicit deterministic ASCII-insensitive folding. Ordinary,
qualified and linkage names participate where available. Report matched fields,
returning each physical record once.

Apply kind, role, provenance, metadata-origin and source-path filters before
presentation limits. Selected Artifact is the default scope. All Open Artifacts
captures a fixed admitted-context set and inventory revisions; it discovers and
admits nothing. Combined publication is atomic across the captured scope. Failure
in any required scope prevents a new combined publication. Safely identified
unsupported coverage is reported without implying failure or artifact-wide
completeness.

Order independently of locale by qualified/display name, source provenance,
kind and stable physical identity. Define deterministic missing-field ordering
in the accepted schema. Full names and provenance remain authoritative for
matching, ordering and actions. Summaries carry original lengths and explicit
truncation; renderer escaping preserves binary-safe meaning.

Before first publication, prove every matching record can satisfy the bounded
mandatory representation. Schema bounds and metadata examination can establish
this without eagerly constructing every window. An unrepresentable record fails
the query; never silently skip it.

Previous/Next uses stable ordinal intervals and validated cursors. Every
representable match in a successfully completed scope remains reachable.
Reconstruction reproduces the captured scope, complete ordered sequence and
exact established variable window boundaries, including after index eviction or
helper restart. Aggregate pressure cannot shrink a canonical window or change
the sequence; fail the request and preserve the old valid window.

Closing an artifact cancels affected requests and makes the captured query
non-advanceable. Independently valid bounded display metadata can remain
historical without backing. Visibility grants no action authority or guarantee
of recoverable full details. Reopen never reactivates old queries. Malformed
supporting metadata withdraws affected facts; it cannot be kept as trustworthy
historical information.


### Reusable index and query core (SE09, partial)

`index` builds an immutable, reconstructible inventory from complete provider
records. Each record keeps its exact content/section/unit/record identity, kind,
role, complete available name fields and recorded source-path/coordinate metadata.
The index also retains the captured artifact coordinates, metadata-origin role
and full origin spelling. Missing text is distinct from available empty text;
coordinate availability is explicit, so a recorded zero column is not mistaken
for missing information. These fields are discovery metadata, not Source,
location, storage, runtime-mapping or access authority.

The provider must establish the native scope, eligible roles/locality and all
metadata dependencies before supplying the inventory. Copying coordinates or
classifying DATA cannot establish nonlocality or a validated definition. This
core neither parses DWARF nor turns a complete supplied catalog into a claim of
artifact-wide coverage. Required unsupported/unexamined coverage and independent
validation evidence remain duties of the enclosing provider/publication owner.

Construction borrows complete unchanged provider arrays and byte spans. It first
checks record shape, captured content agreement, supported catalog kinds/roles,
field framing and aggregate size arithmetic. It then reserves and copies all
records, ordinal storage, source-derivation descriptors and full text, including
the origin. Retained allocations
and bookkeeping use the required index account. Allocation follows actual
inventory size, not the configured record ceiling. Composed index/count allowances
follow the [resource policy](#measured-metadata-capacities). Allocation failure or cancellation/discard
makes no partial inventory available and cannot change another completed index.

Sorting uses cooperative in-place heaps over ordinals. A physical-identity pass
rejects duplicate input records even when their names disagree. Display sorting
then compares full unsigned bytes, choosing qualified name when available,
otherwise ordinary name, otherwise linkage name. Within this single inventory,
the remaining keys are the complete ordered source-path sequence, available
record line and column, kind, then exact physical identity. Missing fields sort
last; available empty text and zero coordinates retain their values. Record input
order, locale and identical summaries
cannot choose the result sequence. Distinct `.symtab` and `.dynsym` entries remain
distinct even when names or apparent addresses agree.

A record may retain multiple complete recorded source paths. Each derivation
keeps its physical declaration-file owner, derivation number, independently
available line/column and ambiguity status. Equal paths and equal numbers do not
merge owners. Providers enumerate derivations deterministically. When a vector
is supplied, the input single source-path field is absent; the owned index derives
its display summary from the first entry. That entry is a display representative,
not a selected or canonical Source location. The original optional single-path
input profile remains supported. Partial source coverage and unresolved choices
have separate record flags. Source counts must fit the window's unsigned 32-bit
representation; failure rejects the index rather than omitting records.

One index step performs a bounded descriptor, copy, heap or comparison action.
Copies inspect at most the supplied byte allowance; comparison bounds that
allowance across both operands. There is no `qsort`, recursive traversal, I/O,
pathname reopen or constructor-time catalog traversal. Source evidence remains
borrowed through construction; completed indexes own their text independently
of provider scratch. They are disposable metadata, not frontend evidence owners.

`match` compiles exact, prefix or substring patterns, retaining all query bytes
under a required caller account. Deterministic ASCII folding affects only bytes
A–Z; NUL and non-ASCII bytes retain their binary meaning. Substring matching uses
a cooperatively built prefix table, preserving fallback state across arbitrary
input chunking. Compile/feed calls perform at most 256 byte/fallback actions;
failed API requests preserve state. A field result requires its complete declared
extent, including after an early match/mismatch. No summary is used as a search
operand, and no locale-dependent or general Unicode matching is introduced.

`search` borrows a completed index and compiled patterns and owns an independently
accounted complete match plan. Kind, role, provenance, metadata-origin and optional
recorded-source-path filters precede collecting hits. The path filter has its own
explicit match mode/folding and examines every available derivation until one
matches. Multiple matching paths still produce one physical-record hit. Bytes
are never concatenated across alternatives, and the displayed representative need
not be the path that matched. An absent path cannot satisfy an active filter.
Partial coverage remains qualified by the provider and the record's flags.
Defaults select function/data definitions from DWARF and either metadata origin.
ELF tables and declarations require explicit selection; a zero filter mask selects
nothing. A required explicit empty name pattern browses the selected inventory,
including unnamed records. Each physical record appears once, with matching
ordinary/qualified/linkage-field bits, in the established index order.

A query step performs at most 256 metadata, byte or fallback actions. Separate
queries borrow an index without changing its order or one another's state.
Partial and cancelled plans expose no hits. There is no presentation ceiling on
total matches; the fixed window ceilings apply to the later window builder.
All reserved match capacity, including unused slots, stays charged until destroy.
Captured scope/evidence, shared helper dispatch and the publication/reconstruction
owners below compose this core without changing its single-inventory contract. The native ELF and DWARF providers below populate this core. The bounded window/codec foundation
below consumes these complete plans. These components activate no UI discovery,
helper submission, expression evaluation or target access.


### Bounded display windows and payloads (SE09, partial)

`window` constructs independently owned display windows from a complete
single-inventory query. Query record/scope getters resolve through the query's
own index, preventing a caller from substituting an unrelated index. Construction
borrows that query and its unchanged dependencies until completion or discard;
a completed window retains no source-query, index, pattern or input-frame lease.
It owns the exact serialized bytes and bounded ordinal-offset bookkeeping under
a required allocation account. Getters expose nothing before complete success.

Each window retains the caller-assigned, nonreused committed-query identity,
consumer revision/generation, exact captured artifact coordinates, metadata
origin and total match count. This query generation is independent of helper
process generation. Rows preserve physical identity, kind, role, coordinate
availability, matched-name-field bits, source-derivation count and partial/ambiguous
source status. Ordinary, qualified and linkage names,
recorded source path and artifact-origin spelling retain raw summaries, original
lengths, availability and explicit truncation. Available empty text is distinct
from missing text; embedded NUL and non-ASCII bytes remain ordinary binary data.
The renderer must escape them. These summaries cannot supply action arguments.

For this schema, every supported index record has a mandatory representation
within the fixed [representation constraints](#fixed-representation-constraints).
The maximum payload is 295,328 bytes: a 160-byte header, an origin summary of at
most 256 bytes, and at most 256 rows with 128-byte fixed prefixes and four
summaries of at most 256 bytes each. Compile-time checks also include the complete
owned window object in the 1 MiB frontend ceiling. Full text lengths and numeric
coordinates use 64-bit fields. This establishes representability for the complete
query without constructing every window or skipping a long record.

Canonical intervals begin at multiples of 256 and contain 256 matches except
for the final interval. An empty query has exactly the interval [0, 0).
Previous/Next preserves the query identity, captured scope and total, and returns
the exact adjacent interval. This fixed schema fits the maximum row count; later
schemas with different established boundaries must preserve those boundaries.
Allocation failure cannot reduce an interval or silently change the sequence.
The caller retains its independently owned old window while constructing a
candidate; both charges remain live. Cancellation or failure exposes no prefix.

The private version-2 payload uses explicit big-endian integers and the `TBSW`
magic, independently of host C layout. Its header carries length, query identity,
artifact capture, origin, row count, total and interval, then an origin-text
descriptor. Each row carries physical coordinates, kind/role, matching bits,
line/column and availability/partial-source/ambiguity flags, an unsigned 32-bit
source-derivation count, then four text descriptors and their raw summary bytes.
The count is consistent with source-summary availability; it counts retained
derivations, including equal paths, without identifying an actionable choice.
Full alternatives remain in the index for filtering and bounded detail retrieval.
The fixed row prefix and representation ceilings are unchanged. Version 1 is
rejected as unsupported rather than reinterpreting its reserved fields. Text descriptors carry original length, summary length and
availability/truncation flags. Reserved row bits must be zero. Exact framing,
canonical intervals, known enums, field consistency, physical-ID shape and
within-window ID uniqueness are checked before a decoded window becomes visible.
Unknown versions return Unsupported. No addresses, descriptors or permission are
transferred.

One service call handles a bounded header, row or allocation action; copying is
at most 1,280 text bytes and duplicate checks compare at most 128 prior identities
before yielding. The decoder borrows one complete immutable frame during service
and then owns an independent copy. No ABI-dependent structures are transmitted.
The codec is not yet connected to a helper operation or frontend publication.
Its checks cannot establish native metadata truth, full-text order, cross-window
uniqueness, coverage or current scope. The enclosing owner must still validate
expected identity, captured revisions, consumer interest and all dependency
evidence before atomic publication. Closing, stale evidence, historical display
and withdrawal remain separate lifecycle decisions. Unit reconstruction proves
this schema's deterministic intervals after rebuilding an index. The combined
publication owner below validates explicit worker/cache reconstruction.


### Explicit ELF discovery provider (SE09, partial)

`elf_catalog` composes complete native symbol-table validation, full linkage-name
acquisition and immutable index construction over one captured artifact inventory.
The caller supplies an independently validated linked-ELF directory, exact frozen
backing/descriptor, artifact capture, metadata origin and an explicit `.symtab`,
`.dynsym` or combined selection. Section types identify tables; section-name
availability does not control discovery. No directory discovery, pathname reopen,
companion admission or GDB query occurs. DWARF remains the default Search
provenance; this explicit ELF provider does not substitute for it.

Preflight bounds all framed selected raw entries before filtering. Its positive
entry ceiling and construction/index accounts require explicit caller settings;
composed defaults follow the [resource policy](#measured-metadata-capacities). Record/offset arrays use actual
preflight counts, including otherwise excluded raw entries. Unsupported table
profiles retain coverage limitations rather than guessed record counts. Complete
native validation then checks each supported selected table, all its names and
required dependencies before any records from that table are collected. A later
malformed table fails the whole private candidate, including earlier valid rows.

The supported catalog contains ordinary section-defined `STT_FUNC`, `STT_OBJECT`
and `STT_TLS` entries, including locals and unnamed entries. Distinct table
entries retain exact content, table kind, section and record offset. ELF-defined
entries use the definition role; undefined entries are not language declarations.
Raw names populate only the linkage field. The provider does not synthesize
ordinary or qualified language names, demangle symbols or infer source paths
from `STT_FILE`. Binding/type and ordinary section reference do not establish
language locality, executable/storage footprints, runtime mapping or access.
TLS is discoverable metadata; its runtime actions remain unsupported.

Coverage distinguishes selected, validated and unsupported tables. For validated
tables, raw entries partition into supported definitions, undefined references,
special storage/reference categories, ordinary untyped entries, known SECTION/FILE
entries and unsupported typed entries. TLS counts are a subset of definitions.
No selected tables is distinguishable from unsupported selected tables and from
a validated table with no eligible definitions. Only known unavailable table,
string-table or extended-index formats produce table coverage gaps. Reader,
descriptor/protection, resource and malformed-data failures never become a
successful incomplete catalog. Complete coverage metadata accompanies the
completed producer; later query/publication owners must retain it independently
of index/cache lifetime.

Full name lengths are summed with checked arithmetic. Contiguous name storage,
record descriptors, offsets, reader scratch and simultaneous candidate-index
ownership remain charged. Names are reread only from exact frozen backing through
the bounded reader and copied in service slices, including names longer than a
reader window. Index matching and ordering use these complete bytes. One service
call performs a directory, decoder, record, reader, copy or index action within
the supplied byte bound; the outer job retains cancellation, deadline and
supervision duties. Cancellation or failure exposes neither an index nor a
coverage prefix. Complete success retires temporary readers/arrays; index
ownership can then transfer once to its own account owner. No independent
frontend validation evidence or action authority transfers with that cache.

This provider is composed with queries and window encoding in maintained native
tests and the helper/publication owners below. Full combined failure acceptance
remains open. Existing Symbols
UI behavior is unchanged.

### Retained DWARF sources and exact lookup (SE09, partial)

`dwarf_sources` composes the native unit-header, abbreviation and DIE decoders into
one retained helper-local inventory. The caller supplies a complete validated
linked-ELF directory, exact artifact capture, pinned frozen descriptor and explicit
INFO/TYPES section selections with their abbreviation-section associations.
Selections stay unchanged through construction; the directory and backing lease
outlive bounded discard. A missing abbreviation association is an explicit
unit dependency. Duplicate selected section identities are rejected rather than
counted twice. No pathname, companion or section-name discovery occurs.

Construction adopts complete child inventories only. Unknown framed headers,
unsupported selected sections, unsupported schemas/bodies and missing associations
remain distinct coverage or dependency outcomes with physical scope/unit identity.
Malformed supported metadata, reader/protection errors and resource failures fail
the complete candidate; they do not expose an earlier prefix. Missing close-on-exec
is a descriptor failure, never successful incomplete format coverage. Supported
units retain exact header, DIE and attribute coordinates, including non-split
partial/type units and mixed DWARF32/DWARF64 contributions. Structural availability
does not establish definition, name, semantic type or location interpretation.

Abbreviation objects share storage only within the captured backing when section,
table offset and DWARF version agree. DIE borrowers retire before those objects
and before header owners. One discard call releases at most one child decoder;
remaining ownership and charges persist until subsequent calls complete cleanup.
Borrowers must retire before discard begins. Reclaiming this helper cache does not
invalidate independently owned frontend evidence or historical display metadata.

Every retained decoder, reader window, array and simultaneous child construction
uses the required cache account. Positive scope, unit, unique-abbreviation, DIE and
attribute ceilings are supplied explicitly; composed defaults follow the
[resource policy](#measured-metadata-capacities).
Native private prepasses remain allocation-bounded by that account; cumulative
count ceilings are checked before adopting complete child inventories. Arrays use
actual captured counts rather than reserving every configured allowance. Retained
per-decoder reader capacity is part of sizing, not a production memory or latency
claim. The outer job owns cancellation, deadlines and revision/interest checks.

Caller-owned bounded lookup cursors resolve exact backing/section/unit/DIE
coordinates and reconstruct entry indexes without making them identities. Signature
lookup examines the whole captured header inventory before accepting a unique
physical type-unit target. Conflicting signatures, incomplete coverage, missing
units/DIEs and unavailable dependencies remain distinguishable. An explicit
`ref_addr` INFO-scope selection still uses `reference_info`; the broker never guesses
an information section or retargets to another artifact. Lookup allocates nothing,
reads no files and exposes a target only after complete resolution. A physical DIE
boundary does not prove semantic type agreement or authorize an action.

This foundation supplies retained inputs for the semantic DWARF producers and
catalog below. The scope, evidence, helper and publication owners below integrate
these retained inputs. No Symbols UI or live action follows from this source cache.

### Composed DWARF semantic context (SE09, partial)

`dwarf_semantics` composes exact source lookup, direct entity/role interpretation,
relationship validation, recursive declaration contexts, locality and physical
inline ancestry for one selected physical record. It borrows a ready unchanged
`dwarf_sources` inventory and returns complete borrowed metadata only after every
required phase succeeds. The selected cached entry index is reconstructed from
physical coordinates. Distinct definitions and declarations remain distinct;
declaration flags are never inherited through specification/origin links.

The relationship graphs retain specification, abstract-origin and namespace
extension provenance. Every terminal relationship context contributes its own
anchor; recursive scope construction validates all alternatives and detects mixed
lexical/relationship cycles. Locality then distinguishes supported nonlocal
contexts from function/inline/block barriers without depending on names.
Physical inline ancestry is checked separately with the exact retained schema,
including abstract and concrete markers. These claims do not establish emitted
code/storage, source-language expressions, runtime correspondence or authority.

`ref_addr` relationships require explicit source-scope to INFO-scope associations
within the captured backing. Missing associations remain dependencies; duplicate
source associations conflict, and invalid indices or non-INFO targets are rejected.
An explicitly selected empty or unavailable target inventory cannot be replaced
with another scope. The relation validator checks exact target DIE boundaries,
tag compatibility and self edges; missing/interior targets, unknown coverage and
cycles retain their typed diagnostics. Supplementary/signature relationships
retain the existing unsupported semantic profile. Type-signature references for
type interpretation remain a separate source-lookup capability.

A required construction account charges state, unused arena capacity, inline
facts and every simultaneous retained graph/context proof. Positive capacities
bound the complete scope-node/edge arenas, each scope's relationship graph and
physical inline facts. Arena capacities are capped by captured inventory bounds;
relationship/context construction reuses one bounded workspace. Requested scope
proofs retain only their completed graph nodes and context anchors, copied before
borrowing in service calls limited to 256 steps and 64 KiB. The account also bounds
their aggregate, including scratch and concurrent candidates. Composed defaults follow
the authoritative [resource policy](#measured-metadata-capacities).
Cleanup revokes borrowed results before releasing scope borrowers and then at most
one retained proof per call. Cache reclamation does not revoke independent
frontend evidence.

Each service call performs one bounded primitive, lookup, association or allocation
transition. Cancellation and resource, dependency, unsupported, conflict/cycle,
malformed and invalid outcomes expose no successful prefix. Outer jobs retain
request/consumer identity, captured revisions, deadlines and progress supervision.
This composition performs no file I/O, discovery, target access or recursion.
The name/signature and catalog producers below consume these semantic contexts.
Independent evidence, helper dispatch and frontend publication belong to their
separate owners below. No Symbols UI or live action becomes available through this metadata
foundation.

### Composed DWARF names and complete bytes (SE09, partial)

`dwarf_names` composes inherited ordinary/linkage text and validated qualification
over a completed semantic context. The caller pins that context, the same captured
source inventory, directory and frozen descriptor. Explicit shared string,
line-string and string-offset section bindings must apply to every required unit;
missing bindings are dependencies. This shared-binding profile does not establish
coverage for units requiring different section-role associations. There is no
section discovery, source reopening, demangling or debugger query.

Completed pointer-free text facts are adopted before child scratch is retired.
Their original source, unit-root, abbreviation and string-table dependencies stay
pinned independently. Root ordinary-name facts are reused for qualification;
other scope names are resolved only when requested. Each language fact comes
from the exact terminal unit root, including its schema for implicit constants.
Alternative inherited values and qualified-context derivations must agree under
the existing validators. Value representatives do not merge physical records.

The completed producer owns all bytes of each available ordinary, qualified and
linkage name. Qualification joins validated components with literal `::` bytes;
components remain opaque, including embedded separators and non-ASCII bytes.
Materialization follows the validated recipe's prefix lengths without recursion,
with bounded exact-backing reads and copies. Matching/ordering consumers can use
these full byte spans; no display-summary ceiling is substituted for full text.
Recorded names and linkage names do not establish a usable GDB expression.

Field availability is independent. Available empty text differs from an absent
attribute. Unnamed root qualification is explicit; an unsupported qualification
profile yields a partial result with independently validated ordinary/linkage
fields and the exact qualification diagnostic. No qualified spelling is guessed.
Conflicts, malformed metadata, unresolved required text dependencies, allocation
or reader failures expose no successful prefix. Unsupported qualification cannot
be presented as complete artifact coverage.

The required construction account charges state, actual scope slots, adopted
facts, child scratch and simultaneous full-name storage. A separate positive
caller-supplied aggregate text-byte ceiling bounds the sum of all three complete
fields. Composed allowances follow the authoritative
[resource policy](#measured-metadata-capacities). Actual byte storage is
reserved only after complete lengths and checked arithmetic; empty results cause
no zero-byte allocation. Cancellation and exhausted child/aggregate accounts
preserve ownership through bounded cleanup. Qualification borrowers retire before
adopted facts, and each subsequent cleanup step releases at most one slot.

Outer jobs retain identity/revision checks, interest, absolute deadlines and
supervision. Interrupted reads without advancement do not manufacture progress.
The producer creates no independent frontend evidence or runtime/access authority.
Callable signatures and declaration provenance are composed by the producers below.
The DWARF catalog below populates the index; the helper and frontend publication
owners below consume its complete output. Existing
Symbols UI behavior and live GDB operations are unchanged.

### Composed DWARF parameter sources (SE09, partial)

`dwarf_parameters` composes the existing direct-inventory, explicit-correspondence
and source-selection validators over ready retained sources and a completed
callable semantic context. Its inputs pin the same capture and explicit INFO
associations. Exact physical lookups reconstruct entry indexes for every callable
relationship node. Each direct inventory retains formal parameters and variadic
markers in physical order, including empty inventories.

Parameter relationship proofs are retained under independent child ownership.
Only explicit validated links establish correspondence; equal names, types and
positions never substitute for links. The existing reachability and one-to-one
checks reject contradictory mappings without exposing a prefix. Source selection
examines every captured callable tree, preserves potentially reduced type-unit
inventories and reports missing links, unknown children, alternatives and absent
source lists as explicit partial reasons. It does not concatenate lists or remove
object/artificial parameters.

The construction account charges state, actual callable slots, counted direct
inventories, child semantic proofs, correspondence arenas and selection workspace.
The caller supplies positive ceilings for aggregate physical parameter entries
(including variadic markers) and aggregate retained parameter-relationship records.
The latter counts every graph node, including its root; it bounds candidate
correspondence storage rather than promising that many established links. Child
semantic limits are separately explicit; composed defaults follow the
[resource policy](#measured-metadata-capacities). Arrays follow actual counts; primitives requiring
a nonnull empty arena
receive one charged sentinel slot. An exhausted child, aggregate count or byte
account fails the operation. Charges remain held until cleanup confirms release.

Each service call performs one bounded child action or allocation transition,
with 1–256 metadata steps per child. No file read, discovery or recursion occurs.
Outer jobs enforce captured revisions, interests, deadlines and supervision.
READY/PARTIAL getters require the pinned source and semantic owners still to be
ready with the captured identity. Cancellation and all other failures expose no
successful prefix. Cleanup revokes getters, retires selection/correspondence
borrowers, then releases at most one retained child or inventory per call.
Independent frontend evidence is unaffected by reclaiming this cache.

The completed view supplies source-list provenance for later callable composition.
It does not establish parameter types, cv/ref qualifiers, a complete descriptive
signature, a valid GDB expression, runtime correspondence or access authority.
The type and callable producers below consume these parameter facts. Eligible
DWARF catalogs, captured scopes, helper dispatch and frontend publication below
compose these facts into the SE09 metadata foundation.

### Composed DWARF type recipes and references (SE09, partial)

`dwarf_references` composes the native inherited-owner selector and physical
reference validators over ready retained sources and a completed semantic graph.
It resolves `DW_AT_type` and `DW_AT_object_pointer`, retaining every physical
owner, attribute, raw reference and exact target. Absence is a completed result
with its owner-selection proof; distinct owners remain distinct even when their
targets agree. Physical target validation establishes neither semantic type
agreement nor a valid object parameter.

Each owner uses its own CU for unit-relative references. `ref_addr` requires that
owner's explicit source-scope/INFO-scope association; missing or conflicting
bindings fail without substitution. Signature references scan the complete
captured header inventories before selecting an exact type DIE. Duplicate
signatures, unsupported coverage, unavailable target bodies and interior offsets
retain their respective conflict, unsupported, dependency or malformed outcomes.
Supplementary references remain unsupported. No discovery or file I/O occurs.
State and graph-sized owner/fact arenas use the required construction account.

`dwarf_types` composes those references, semantic contexts, complete leaf names
and the existing type-recipe validator. The initial grammar retains outermost-first
pointer/reference and cv/restrict constructors, ending at named base, alias,
record or enum leaves. Named records and aliases are opaque leaves, not layout or
underlying-type equivalence claims. Unsupported constructors, absent constructor
targets and alternative physical targets preserve explicit partial reasons.
Identical names do not make different physical target types equivalent. Cycles,
non-type targets, malformed data, required dependency and resource failures expose
no successful prefix. Anonymous or unsupported leaf qualification does not produce
a fabricated complete type spelling.

The root semantic owner, sources, directory, frozen descriptor and explicit
section/INFO bindings remain pinned. The shared section-role profile is the
[name producer's profile](#composed-dwarf-names-and-complete-bytes-se09-partial).
A positive caller-supplied type-node ceiling is capped by the captured DIE count;
the construction account charges that full arena capacity, state and all lazy
child proofs/names/reference storage. The leaf's aggregate full-text ceiling and
child semantic limits remain separately explicit; composed defaults follow the
[resource policy](#measured-metadata-capacities). Construction exhaustion fails without publishing a prefix.

Service advances one bounded child or allocation transition. Type service accepts
64–65,536 bytes; metadata children advance at most 256 steps. Interrupted reads
without advancement do not reset meaningful-progress supervision. Only completed
READY/PARTIAL views are exposed, while their source/root captures remain valid.
Outer jobs retain revision, interest, cancellation and deadline enforcement.
Cleanup revokes views and retires recipe borrowers before releasing at most one
child owner per call. Reclaiming these helper caches does not invalidate
independently retained frontend evidence.

The completed result is a descriptive metadata recipe with complete named-leaf
bytes. It is not a rendered function signature, an ABI/layout proof, a valid GDB
expression or runtime/access authority. The callable producer below consumes
these recipes. The catalog below uses independently scoped discovery metadata;
captured-scope/helper/frontend integration belongs to the separate owners below.

### Composed callable signatures (SE09, partial)

`dwarf_callable` composes parameter-source reconciliation, full qualified names,
exact source-unit language, inherited flags/references and complete type recipes.
The root semantic owner and every source/section/binding dependency stay pinned.
Language comes from the selected parameter source's physical CU root, including
retained abbreviation evidence for an implicit constant. Flags use their exact
captured relationship graphs; type/object-pointer references use each physical
owner's unit and explicit INFO association. No spelling or parameter position
substitutes for object identity or class correspondence.

The [callable grammar](#descriptive-callable-recipes-se06) remains authoritative.
All parameters remain in source order, with explicit, object, artificial and
unspecified roles. Validated object-pointee qualifiers establish method cv;
qualifiers on the pointer object do not. Known DWARF4 ref-qualifier limitations,
C prototype limitations and missing/alternative/unsupported type evidence remain
partial. Unnamed or unsupported callable qualification makes this descriptive
profile unavailable while leaving independently valid base metadata intact.
Conflicts, malformed required metadata, missing dependencies and resource/read
failures expose no callable/signature prefix.

The producer also materializes a complete byte-length-delimited descriptive
signature. This text intentionally names metadata roles and constructor kinds:

```text
f(explicit(int)) -> int; member=ordinary
Device::f(object(pointer(const(Device))), explicit(int)) -> int; member=instance; cv=const; ref=none
f(explicit(missing_type)) -> int; member=ordinary [partial]
```

Named leaves are opaque complete qualified-name bytes. Pointer/reference and
cv/restrict constructors use the [type grammar](#composed-dwarf-type-recipes-and-references-se09-partial).
Unavailable or alternative types use `partial_type`; absent parameter types use
`missing_type`; a proved absent return uses `no_recorded_return_type`. No void,
constructor or destructor syntax is invented. Unavailable parameter inventories
are labelled `unavailable_parameters`. An unavailable member/cv/ref profile is
labelled accordingly; partial recipes always carry `[partial]` and retain their
structured reason mask. The typed result, rather than parsing this descriptive
text, determines availability and completeness. Names can contain punctuation or
non-ASCII bytes; renderer escaping remains necessary. The string is never a GDB
expression or overload-selection proof.

A bounded preflight computes the complete representation before reserving its
actual byte storage. A second bounded traversal materializes the same immutable
inputs. Each service call performs one child, lookup, allocation, token or bounded
copy action; metadata children advance at most 256 steps and byte copies use the
64–65,536-byte service allowance. Full names and type leaves are never replaced by
display summaries. Interrupted child reads without advancement do not inflate
meaningful progress. Outer jobs retain deadlines, interests and revision checks.

The required construction account charges state, actual selected parameter slots,
all retained child proofs/flag arenas and simultaneous signature storage. A
nonnull empty parameter arena receives one charged sentinel slot. Positive
parameter/relationship/type/text ceilings retain their existing definitions; the
separate positive signature-byte ceiling bounds complete signature text. There
are composed defaults in the [resource policy](#measured-metadata-capacities). Getters require a
completed READY/PARTIAL
candidate and valid pinned captures. Cleanup revokes getters and retires callable
borrowers before at most one child owner per call. Reclaiming this helper cache
creates no independent frontend evidence and grants no runtime/access authority.
The declaration-provenance producer below resolves recorded source metadata.
The separate scope/evidence, helper and publication owners below compose this
producer without transferring action authority.

### Composed declaration provenance (SE09, partial)

`dwarf_provenance` composes inherited declaration coordinates, native line tables
and complete recorded paths for one exact semantic record. Its ready source and
semantic owners, section directory, frozen descriptor and explicit shared section
bindings remain borrowed through bounded cleanup. The required construction
account charges state, all physical owner slots, child decoders, complete strings,
paths and simultaneous growth/replacement storage. Positive count/text/path
ceilings are explicit, with composed defaults in the [resource policy](#measured-metadata-capacities);
paths allocate from actual input bounds and
line arenas grow within their ceilings instead of reserving the full allowances.

File, line and column inheritance are examined independently over the complete
relationship graph. Field-major slots retain examined absence and raw owner
attributes; numeric facts are available only after native constant validation,
including exact abbreviation evidence for `DW_FORM_implicit_const`. Every distinct
physical file owner becomes a separate candidate, even when its bytes or numbers
agree with another owner. A candidate's line and optional column must have unique
validated owners in that file owner's physical unit. Multiple or cross-unit
alternatives leave coordinate ambiguity explicit; missing required coordinates
remain dependencies. No record is selected by filename, basename or numeric
agreement. Missing declaration-file metadata and encoded file zero remain
separately inspectable outcomes.

Each candidate uses its own CU root's unique `DW_AT_stmt_list`. `dwarf_line`
checks contribution framing from the explicit line section's start, rejects an
interior offset and validates the selected complete prologue and program through
the existing line-table versions 2–5 decoders. Target address width, line version
and DWARF offset format remain independent. Arena growth reparses the same frozen
scope under the same operation deadline and account; it is finite and bounded by
the caller's ceilings. Unsupported framed profiles remain candidate coverage
limitations. Malformed supported metadata, conflicts, I/O failures and exhausted
budgets prevent publication of the entire provenance result.

The selected file's full path, directory, default compilation context and exact
CU `DW_AT_comp_dir` are resolved from their explicit retained string dependencies.
DWARF5 default-directory and CU-root derivations remain separate, including when
they produce equal paths. The existing source-context validator reconciles them;
disagreement remains visible without selecting the first candidate. Relative
compilation context can use only the explicitly supplied captured absolute image
directory. This producer performs no source substitution, normalization, source
file open or checksum comparison. Recorded paths establish neither local source
existence/correspondence nor runtime/action authority. Legacy dynamic file entries
retain their exact line-program event provenance.

A step advances one bounded child, lookup, allocation or copy action. Metadata
children inspect at most 256 steps; byte readers/copies use the 64–65,536-byte
service allowance. Interrupted reads alone do not advance progress. Outer jobs
retain request/consumer identities, capture checks, interests and deadlines.
READY/PARTIAL/ABSENT getters appear only after all fields and candidates finish
and both captured owners remain valid. PARTIAL retains unavailable/ambiguous
candidates and coordinates explicitly. Cancellation or failure exposes no prefix.
Cleanup revokes getters and retires at most one candidate per call, releasing its
borrowers before their line/string/path owners. These helper-local results create
no independent frontend evidence.

The DWARF catalog below preserves these alternatives through the index's source
vectors, filtering and window status. Captured scopes/evidence, shared helper
jobs, protocol dispatch, atomic frontend publication and supervised reconstruction
remain separate integration work. The Symbols UI and live consumers do not use
this producer yet.

### Eligible DWARF catalog and index (SE09, partial)

`dwarf_catalog` builds one reconstructible index over ready captured native
INFO/TYPES inventories. The caller pins the complete source owner, validated
section directory, explicit INFO associations, shared string/line roles, retained
descriptor, metadata origin and captured image-directory context. Construction
starts with no selected semantic context: each physical subprogram or variable
receives its own native semantic proof. The producer performs no section/path
discovery, companion admission, executable invocation or debugger request.

A bounded preflight counts every subprogram/variable candidate before filtering
and enforces the positive entry ceiling. Arrays follow actual candidate counts.
Supported function definitions/declarations and proven nonlocal variable metadata
populate the index. File statics and supported C++ methods preserve their exact
physical records. Declaration role stays direct; query defaults still select
definitions and declarations require explicit opt-in. Local variables are excluded
using validated declaration context, not external linkage or storage duration.
Inline instances remain separately counted metadata for explicit details. Other
tags, including named types, introduce no search category. Discoverable data is
not a claim about storage, TLS support, object size or runtime accessibility.

Each eligible record composes full ordinary/qualified/linkage names and declaration
provenance. Unsupported qualification can retain independently valid raw names.
Every available recorded path derivation retains its physical file owner and
coordinate/ambiguity metadata. Multiple or conflicting physical source candidates
never collapse into one chosen Source location. Record-level line/column is present
only for one unambiguous candidate with supported coordinates; full alternatives
remain independently inspectable. Unavailable source profiles remain explicit
partial-source coverage. This catalog does not construct callable signatures or
claim type/layout validity; those independently requestable producers retain their
own validation scopes.

Unsupported framed unit/semantic/name profiles retain coverage counts. Missing
required unit/relationship/string dependencies, conflicting supported metadata,
malformed input, resource exhaustion and operational read failures reject the
entire candidate catalog. An out-of-range declaration-file number is malformed
metadata, including when it is detected after another record has completed.
No successful prefix or unchecked field is exposed. Coverage partitions eligible
definitions/declarations, functions/nonlocal data, excluded locals and unsupported
candidate records while retaining the source inventory's unit/format coverage.
Partial name/source fields and retained path derivations have separate counts.
These counts describe the captured supported scope, not artifact-wide completeness.

The required construction account charges candidate arrays, adopted full text,
source descriptors, live child proofs and concurrent old/candidate storage. The
required index account charges its independent complete copy, including all path
derivations and owned origin text. Both accounts and every positive semantic,
line, text, path and entry ceiling remain explicit; composed defaults follow the
[resource policy](#measured-metadata-capacities).
Each service call advances one bounded child, copy, inventory or cleanup action;
interrupted reads alone do not advance meaningful progress. Outer jobs retain
identities, consumer interests, capture checks and absolute deadlines.

After index completion, temporary record groups and child producers retire in
bounded steps before READY is exposed. Index ownership transfers once; its full
bytes survive provider and disposable source-cache reclamation. Reclamation does
not establish continuing query eligibility after artifact closure or evidence
invalidation. Cancellation/failure retires index borrowers before child and record
ownership. No independent frontend evidence or action authority transfers with
this helper-local cache.

The following sections define implemented captured scopes, independent evidence,
shared helper dispatch and atomic publication/reconstruction. The existing Symbols
tab and live consumers do not use this provider yet.

### Captured query scopes and owned evidence (SE09, partial)

`query_scope` owns a frontend inventory of explicitly opened primary contexts.
The Open coordinator registers independently opened artifacts; relationship-owned
private companions are excluded from that inventory. Registration performs no
acquisition, section discovery or indexing. The selected-artifact request captures
one registered context; All Open captures the complete registered set in increasing
context-ID order. Both retain the exact committed request/consumer identity and
use the existing direct primary/companion inventory captures, including explicit
origin narrowing. Empty All Open and companion-only without an attachment are
valid empty scopes, not discovery failures.

Capture construction reserves actual membership storage, pins registration
identities and captures every primary revision before acquiring at most one primary inventory
per service call. A companion change before an inventory has been serviced still
makes the original request stale. No prefix
member list is accessible. Registry changes during construction make the candidate
stale; any required inventory failure fails the whole candidate. After completion,
new registrations cannot enter or invalidate the fixed captured set. Unregistering
a captured primary, closing required contexts, changing inventory revisions or
withdrawing a supporting relationship immediately prevents further member use.
Re-registering the same context or reopening an origin never reactivates the old
registration identity. A new capture is required.

`evidence` owns immutable groups of typed validation claims independently of
helper processes, catalogs, indexes and decoded caches. Each claim retains its
specific interpretation kind, section-relative examined extent, optional exact
physical record, attribute/profile selector and complete, absent, partial or
unsupported coverage. A complete claim applies only to that specified scope;
valid absence requires an examined scope. Unexamined attributes, malformed data
and unresolved required dependencies cannot become successful absence or
unsupported coverage. ELF directories/tables, DWARF structure, semantics, names,
source provenance and discovery inventories remain distinct claim kinds.

The producer or its validated result importer establishes these claims. This
ownership layer checks their typed shape, arithmetic, content and physical
coordinates; it does not parse metadata or prove an untrusted assertion. Claims
and dependency inputs remain pinned through candidate construction. Claims are
copied, and exact transitive fact dependencies are flattened and retained in
bounded comparison/copy steps. Shared ancestors are retained once per group;
new groups reference only already published facts, preventing dependency cycles.
A missing required dependency, exhausted closure capacity or allocation failure
publishes no group and preserves older valid facts.

The candidate captures a nonreused evidence identity, complete artifact/backing
coordinates, original work identity and helper process generation. Completion
must match all captured coordinates and follows the caller's confirmed worker
release/reap or nonadmission proof. Wrong completion identities consume nothing.
A matching completion consumes the candidate, publishes only after complete
construction and current dependency/inventory checks, and otherwise returns an
explicit failure. Cancellation exposes no fact prefix. Process generation records
provenance; replacing a helper does not invalidate an independently owned group.
The dispatch/publication owners below validate actual helper schemas and exact
release correlation; neither operation is implicit in this evidence component.

Content validity and query eligibility are separate. Unchanged content facts
survive an inventory-only revision change, while old query captures become stale.
Backing withdrawal, context closure or explicit claim-group withdrawal revokes
the affected group and every group whose flattened dependencies include it.
Unrelated groups remain valid. Evicting a decoded cache has no effect on these
owned receipts, and retaining storage alone cannot restore withdrawn claims.

A captured member can bind one exact current discovery-inventory evidence group.
Binding checks its open-context/content/backing identity and retains the group;
there is no implicit replacement or name-based reassociation. The bound group's
specific extents, selectors and coverage remain available to the coordinator.
Having a group for every member means only that independent evidence is retained:
the query coordinator must still check every claim required by its selected
provenance/profile. It cannot infer whole-artifact completeness or permission to
prepare or dispatch actions. Withdrawing bound evidence makes the capture
unavailable. The separate publication owner below retains historical display.

All allocations, retained dependency capacity and concurrent candidates are
charged. Evidence/construction accounts belong within the frontend aggregate.
Fact, candidate, claim, flattened-dependency, primary-registration and capture
capacities are explicit positive inputs with composed defaults in the
[resource policy](#measured-metadata-capacities);
exhaustion is reported rather than shrinking membership or dropping dependencies.
Identity exhaustion also fails closed. Metadata-current checks scan only these
owned inventories/flattened dependencies, without recursive traversal or I/O;
SE10 records their accounted costs under the selected capacities. Evidence
construction services use at most 256 metadata actions. Scope discard releases at most one
member or inventory group per call. Evidence release queues retirement: each
collection call releases one dependency reference or final allocation, avoiding
recursive cleanup even for long dependency chains. Charges and backing leases
remain until confirmed local ownership release; these operations perform no
filesystem cleanup or worker cancellation.

The following dispatcher supplies shared helper jobs and the native protocol.
Atomic frontend publication and supervised reconstruction are described below,
with combined cancellation, resource and failure verification. Neither ownership component
introduces a functional Symbols pane or a GDB/target operation.

### Supervised discovery dispatch (SE09, partial)

`discovery` composes native catalog construction, reusable helper indexes and
bounded query results. `discovery_wire` defines private version-1 payloads using
explicit big-endian integers and counted byte spans. The existing framed stream,
descriptor trailer, partial-transfer handling and supervised process boundary
remain in place. The private startup payload is now 48 bytes; the frontend and
helper use the same executable/schema. There is no external compatibility ABI.

Three operations are available within this internal profile:

| Operation | Work and result |
|---|---|
| `DISCOVERY_BUILD` | Construct one exact captured primary or companion inventory: DWARF, or explicitly selected SYMTAB/DYNSYM tables. Return a complete scoped coverage receipt and reusable index handle. |
| `DISCOVERY_QUERY` | Compile the supplied name/path patterns, complete the match plan and return the requested canonical window using the existing version-2 display schema. |
| `DISCOVERY_DROP` | Remove a generation-bound handle from future lookup; release cache ownership while current borrowers retain their own pins. No file deletion or evidence withdrawal. |

BUILD uses a 304-byte fixed prefix, explicit section/abbreviation selections and
INFO associations, then the protected root spelling and raw origin/image-directory
bytes. Captured context, inventory/content revisions and actual backing slot,
key and extent remain separate. The helper reopens only that protected private
backing and validates its properties; it never reopens the origin or discovers,
admits or attaches another file. Source decoding uses the explicit metadata roles
and capacities from the request. No target or GDB request occurs.

The 400-byte build receipt retains the exact capture, helper process generation,
metadata origin, selected provenance, record count and the producer's distinct
ELF/DWARF coverage fields. Decoding checks reserved bytes, count partitions and
supported field shapes before exposing a value. Partial names/sources and safely
framed unsupported coverage remain explicit. Missing required dependencies and
malformed supported metadata fail the complete build without a usable receipt or
catalog prefix. Failure diagnostics retain the construction stage, available
provider coordinate, DWARF outcome and native reader reason/OS error where known;
an unavailable coordinate is not an actionable record identity.

A cache entry reserves actual bookkeeping and has its own checked index account.
Construction scratch has a separate per-request allowance within the shared
helper decoder budget. Completed indexes own their text and source derivations;
all producer scratch, source inventories and private backing descriptors retire
before successful adoption. Cache capacity counts pending, retained and detached
but still pinned entries. It is independent of the 64-job admission boundary.
Exhaustion fails explicitly, preserving existing entries rather than evicting one
silently or reducing a result window.

Handles increase without reuse within one helper process. The parent preserves
BUILD registration order across root requests: a later BUILD waits until earlier
BUILDs have reported their first advancing step, completed, or retired without
dispatch. That first advancing step follows header validation and cache-handle
registration, before filesystem access. Start reports and unchanged progress do
not release this ordering fence. Subsequent decoding, queries, cleanup and other
operations retain the existing scheduling and cancellation rules; complete builds
are not serialized. Failed or cancelled registration does not block later builds
once its completion or undispatched retirement is established. No retry, resource
increase or new metadata/action authority follows from this ordering rule.

QUERY and DROP also carry the captured helper process generation. An old request cannot bind to or
remove a replacement entry with the same numeric handle after restart. Dropping
a handle blocks new lookups but does not revoke independently held evidence or
interrupt a query already pinning its immutable index. Actual reclamation waits
for those borrowers. Dropping an unfinished construction prevents its new cache
publication. Cache lifetime grants no continuing frontend scope or action
eligibility after context closure, attachment changes or evidence withdrawal.

QUERY has a 112-byte fixed prefix and complete counted pattern bytes. Its
committed query identity remains unchanged across navigation; the enclosing
asynchronous operation has its own request identity. Both boundaries check the
consumer/revision/generation fields, and the publication coordinator checks the exact committed query and pending interest before accepting results.
Each QUERY currently reconstructs a complete match plan from its retained index,
so it uses the heavy query/reconstruction deadline, with interactive scheduling.
No ready-plan-only fast window operation is claimed. Search-plan caching and
further performance work remain separate from the recorded SE10 observations. Matching, complete
ordering, mandatory representation and canonical boundaries remain defined by
the existing query/window core; the dispatcher never orders truncated summaries.

Only BUILD can share consumer interests among the resource-bearing operations.
Sharing is explicit for an already identified identical captured construction
plan, never inferred from a pathname, name, address or digest. Each consumer owns
its completion and cancellation independently. Cancelling one interest preserves
construction needed by another. The release notification still names the root
job, after every interest retires and actual worker state/outgoing descriptors
are released or reap is confirmed. Acquisition and other mutable ownership
operations retain their existing prohibition on sharing.

Worker retirement now releases one discovery child/ownership group per turn.
Arguments and backing descriptors stay alive until their borrowers retire;
SETTLED cannot precede that cleanup or the outgoing frame's completion. Charges
remain during delayed cleanup. Parent cancellation escalation and reap rules
continue to apply if cleanup cannot finish promptly. A helper failure discards
its disposable cache without affecting GDB or independently retained frontend
facts; it performs no hidden retry or rescan.

The [helper sizing policy](#measured-metadata-capacities) defines the
explicit startup allowances and composed-producer checkpoint constraints. There
are composed decoder/cache defaults in the [resource policy](#measured-metadata-capacities). These
internal operations
supply per-inventory metadata results. The combined operation and frontend owner
below add publication and explicit reconstruction. A functional Symbols view and
native live actions remain subsequent consumer gates.


### Atomic combined publication and reconstruction (SE09, partial)

`order` supplies one bounded full-field comparator to both index sorting and the
`merged` query core. The latter constructs complete filtered match plans for
all captured inventories before merging their sorted records. Qualified/display
names and every recorded source alternative participate in their original full
byte lengths. Identical physical ordering keys use captured member order as the
final tie-breaker, preserving independently opened contexts rather than merging
them by apparent identity. Unsupported coverage remains attached to its original
inventory receipt. A failed required member prevents a combined publication.

`DISCOVERY_MERGED` is an explicit heavy query/reconstruction operation. It wraps
a complete version-1 QUERY body with its length and the exact ordered handle
inventory; all integers are big-endian. Each handle is pinned independently and
must belong to the captured helper generation. No index is admitted, discovered,
built or replaced by this operation. An empty captured set produces an explicit
empty result. Construction/cache capacity must accommodate the complete selected
scope; exhaustion never silently narrows it.

The private version-1 `TBMW` result has a 104-byte header: complete length,
committed query identity, total, canonical begin/end and a sequence witness.
Each row contains a member ordinal and one counted version-2 singleton window,
retaining exact content/open-context coordinates, metadata origin and bounded
provenance/name summaries. Singleton totals describe only that enclosed row;
the combined header defines the actual query total and interval. Fixed 256-row,
256-byte summary and 1 MiB owned-window/wire ceilings remain unchanged. Schema
bounds prove every eligible record representable before publication. Matching and
ordering never use these summaries. Decoding checks complete framing, canonical
intervals, inner identities, field shapes and member-local physical uniqueness
before exposing any row.

The helper hashes the complete ordered member/context/physical-record sequence
and matched-field flags, including records outside the requested window. This is
a reconstruction consistency witness, not artifact identity, metadata validation
or cryptographic proof of source coherence. Exact frozen captures, complete saved
recipes, original coverage evidence and current scope remain required. Canonical
boundaries are fixed by the complete total and 256-row schema. Reproducing the
currently displayed interval also requires byte-for-byte equality of its complete
encoded window; comparison yields between bounded chunks.

`results` owns one pane's committed plan, pending candidate, displayed snapshot
and bounded retirement slot. Search transfers an already completed fixed query
scope and supplies one exact encoded native BUILD recipe per member. It copies
recipes and complete patterns in bounded service steps before borrowing ends.
The plan retains explicit section roles, capacities, origin bytes, protected root
and exact backing coordinates. There is no path-based reassociation, automatic
companion admission or origin reopen. New accepted searches supersede only that
pane's interest; another pending retirement causes explicit resource rejection.
The old valid snapshot remains readable while its replacement is pending.

For each member, the coordinator verifies the BUILD receipt's exact request,
helper generation, capture, origin and provenance and waits for actual release
or confirmed reap before importing an independently owned discovery-inventory
claim. The claim's selector uses the nonreused committed-query identity to name the exact
retained inventory recipe, rather than every inventory sharing DWARF/ELF provenance.
It establishes no unexamined attributes. Complete/absent/partial/unsupported
coverage follows the producer's scoped inventory and limitations and remains
available separately. Receipt shape checks alone cannot
establish native truth: these claims are accepted only from the exact correlated
supervised native producer. Scope binding remains strict; no result or permission
from unrelated records is inferred.

The candidate then submits the complete combined query, copies its borrowed
reply in bounded chunks, validates the owned combined window and checks every
row against its exact captured member. It rechecks query identity, current
membership, bound evidence and current pane interest immediately before one
pointer replacement publishes the complete snapshot. No helper callback publishes
or reenters the helper. Raw replies, simultaneous old/candidate windows, recipes,
evidence, references and delayed retirement all retain their allocation charges.
Failure, cancellation or stale completion cannot replace an independently valid
snapshot. Resource failure does not shrink a window or hide a required member.
The parent distinguishes a complete correlated worker result from its own
transport/supervision failure. A broken or interrupted frame can report Malformed
without establishing malformed artifact metadata. Even a previously received
producer diagnostic is insufficient without the complete corresponding result.
Only a completed native failure can withdraw the affected metadata/integrity
support on that basis; channel failure preserves independently valid facts.

Navigation retains the original plan and committed identity; asynchronous job
identities come from a separate shared request domain. A lost handle or different
worker generation fails explicitly without hidden retry. Explicit reconstruction
requires an already explicitly started helper and rebuilds only the retained
frozen scope. It compares every original coverage receipt, ignoring only
replaceable cache handle/process fields, then checks complete sequence/total and
any reproduced displayed bytes. Inconsistent supporting reconstruction withdraws
that plan's eligibility. Valid independent evidence survives ordinary helper
restart; failed unfinished operations remain failures.

Closing retains historical display only through an explicit close transition
while support is valid. Pending work is cancelled, cache handles are retired and
scope/backing leases and recipes are released through bounded cleanup. Historical
rows retain display bytes independently and cannot navigate or authorize actions;
reopening cannot reactivate them. Known invalid supporting metadata is withdrawn,
not converted to trustworthy historical information. This internal owner does not
connect Symbols UI, Source/live actions, automatic refresh or target access.
The combined verification below covers independent consumers, shared jobs and
failure isolation. Final foundation acceptance remains separate from F07.

Per-pane member and retained-recipe capacities are explicit positive construction
inputs, with composed defaults in the [resource policy](#measured-metadata-capacities). Member
arrays use checked actual
captured counts. Recipe bytes, including patterns, count within the frontend
aggregate; temporary request/reply storage uses its construction child account.
The constructor checks that child relationship. The coordinator enforces capacities
before allocation/publication and reports resource failure while retaining valid
old results. It never reserves an entire configured ceiling in advance.

### Combined discovery verification (SE09)

The maintained publication harness composes real artifact, scope, evidence and
result owners with one supervised native helper. Thirty-two independent result
owners exercise overlapping searches and navigation over selected DWARF4/5
contexts. They retain separate query identities, selections of metadata and
published windows; these are internal consumer owners, not implemented TUI panes.
Two immediate replacements supersede only their own pending interest. A further
replacement is rejected while the bounded retirement slot is occupied. Cancelling
half the replacements preserves their prior windows without cancelling siblings.

The same helper rejects a 65th underlying job while 64 are admitted, yet accepts
cancellation and releases every cancelled job. One explicitly shared BUILD then
serves 64 independent interests alongside the result owners' navigation. Cancelling
the root and half its interests leaves the survivors eligible for the same complete
receipt. Only the root receives the final worker-release proof after all interests
retire. Sharing is explicit at the dispatcher: separate pane Search commits do not
automatically infer inventory equivalence or deduplicate their BUILD requests.

| Boundary | Maintained combined checks |
|---|---|
| Consumer isolation | 32 result owners, overlapping replacements, cancellation, bounded retirement, sibling navigation and independent cleanup. |
| Shared ownership | 64 job saturation, reserved cancellation, 64 interests on one native BUILD, cancelled root, surviving consumers and exact release. |
| Allocation pressure | Exhausted evidence, temporary reply and frontend candidate capacity preserve the previous independently valid snapshot. |
| Invalidation | Primary membership revision affects only dependent captures; withdrawn evidence/backing cannot become trustworthy history. |
| Process failure | SIGKILL during serviced reconstruction, confirmed reap, preserved independent results, stale old handles and explicit reconstruction in a fresh helper. |
| Complete windows | 600 interleaved records with identical truncated summaries, all three canonical windows, malformed/duplicate rows and byte-exact reproduction after index reconstruction. |
| Cleanup | Every allocation failure in that merge construction, cancellation throughout its service sequence and final frontend/evidence/construction/storage accounts returning to their starting usage. |

Companion membership changes, transitive evidence withdrawal, native producer
failure, descriptor framing, fairness and watchdog/reap behavior also retain their
component checks. Those checks and the combined harness cover the implemented
metadata profile; they do not establish production capacities or latency, UI
responsiveness, live-action safety, remote/backend qualification or F07 acceptance.
SE10 records actual accounted costs; SE11 and later gates wire and verify the
consumers. [Recorded evidence](validation.md#se09-combined-fault-verification--2026-11-30)
distinguishes focused results from the final baseline and maintainer acceptance.

## Helper, scheduling and IPC

Use one supervised helper through a private early entry point in the existing
executable, before ordinary frontend initialization. The independently testable
core decoder has no IPC dependency. One helper serializes active work with shared
construction and independently owned consumer interests; there is no worker pool.

Each pane owns its draft query, committed query, captured scope, published
window, selection and navigation. Bound consumer interests, underlying jobs,
shared construction and completed results awaiting publication separately.
Saturation returns explicit Busy; cancellation/shutdown retain reserved control
capacity. Use finite interactive-first rounds guaranteeing service for admitted
runnable construction jobs. New arrivals cannot indefinitely postpone older work.

Replacing Search supersedes only that pane's old interest. Shared construction
survives while another eligible consumer needs it. Obsolete completions cannot
publish. The old valid window stays visible, distinguished from its pending
replacement.

Track admission, first service, absolute operation deadline, progress timestamp,
cancellation escalation and reap confirmation separately. Meaningful progress
is bounded advancement of the requested operation. Heartbeats do not reset the
watchdog; progress never indefinitely extends an absolute deadline. Blocked
filesystem operations may violate cooperative targets; parent supervision must
remain responsive independently.

Signal only the verified owned helper. Reap before replacement. If safe reap
cannot be established, leave the engine unavailable instead of accumulating
workers. Worker failure preserves independent publications and GDB. Unfinished
operations fail explicitly; no hidden retry or automatic rescan after restart.

### Framed transport

Use a private UNIX stream socketpair, explicit versioned wire encoding,
length-delimited payloads and bounded buffers. Never send ABI-dependent raw C
structures or pointers. The receive state machine is:

1. Receive and validate exactly the fixed header.
2. Receive exactly the bounded declared payload.
3. Receive exactly one descriptor-trailer byte.
4. Validate marker, descriptor count, roles and properties.
5. Dispatch only the complete validated message.

Use `recvmsg()` at every receive boundary. Never cross header, payload, trailer
or subsequent-frame boundaries. Every received descriptor must be close-on-exec;
use `MSG_CMSG_CLOEXEC` on supported Linux configurations and verify required
properties before use. Reject configurations that cannot safely establish the
required descriptor hygiene.

Handle partial transfers, EINTR, EAGAIN, EOF, overflow, unexpected ancillary data,
`MSG_CTRUNC`, missing/extra descriptors and rejected-frame cleanup. The sender
serializes complete frames without interleaving; partial descriptor-bearing
sends cannot duplicate descriptor transfer. Protocol violation or uncertain
association terminates the helper channel, preserving GDB and independent valid
metadata. Cancellation cannot splice bytes into a partial frame. If bounded
orderly completion is impossible, terminate the channel and supervise cleanup.

## Resource policy

Ceilings are not reservations, fixed allocations or RSS guarantees. MiB/GiB are
binary units. Startup configuration is validated before use; values must be
positive, representable with checked arithmetic and consistent with aggregate
and wire/schema constraints. Invalid configurations fail explicitly, never
silently clamp or disable accounting. No pressure-driven ceiling increases.
Implementation gates must document configuration spelling without inventing
available command-line flags in advance.

### Configurable operational budgets

The following operational ceilings are startup-configurable. This retains the
accepted configurability of per-file and aggregate backing admission limits.
Configuration does not alter the fixed representation constraints below.

| Account | Default ceiling | Enforcement owner and exhaustion behavior |
|---|---:|---|
| Admitted file | 256 MiB/file | Parent admission manager rejects acquisition before exceeding reservation. |
| Aggregate logical admission, including reservations/cache | 1 GiB | Parent manager retains existing contexts; rejects new admission; cleanup remains charged until confirmed. |
| Combined frontend Symbol Engine storage | 128 MiB | Frontend allocator/account owner rejects reservation and preserves old valid publications. |
| Shared validation/dependency evidence | 16 MiB | Frontend evidence owner; contained in aggregate; no new unsupported guarantee on failure. |
| Prepared action facts | 8 MiB | Frontend action owner; contained in aggregate; preparation fails without dispatch. |
| Frontend temporary construction | 16 MiB | Construction owner; contained in aggregate; candidate discarded on failure. |
| IPC storage | 4 MiB/process | Transport owner in each process; frontend portion included in aggregate; fail operation/channel safely. |
| Admitted underlying helper jobs, active included | 64 jobs | Parent scheduler returns Busy at saturation; separate reserved control capacity. |
| Consumer interests, including retained completions | 128 interests | Parent scheduler bounds interests independently; Busy preserves other consumers. |

### Fixed representation constraints

These are fixed maximum bounds, not startup-configurable settings. Operational
budget configuration cannot raise them. Windows may contain fewer rows within
these bounds, but reconstruction must preserve established canonical boundaries;
resource pressure cannot silently shrink a window.

| Representation | Fixed maximum | Enforcement owner and exhaustion behavior |
|---|---:|---|
| Result window | 256 rows | Search/publication owner bounds each window; all matches remain reachable. |
| Available name-field summary | 256 raw bytes/field | Schema/publication owner records original length and truncation. |
| Textual provenance summary | 256 raw bytes/summary | Schema/publication owner records original length and truncation. |
| Frontend-owned window | 1 MiB/window | Publication owner reserves complete candidate; unrepresentable match fails query. |
| Serialized result window | 1 MiB/payload | Encoder/receiver validate before publication; no unchecked prefix. |

### Runtime-proof ownership capacities

The initial runtime proof owner permits at most 64 selected instances and 256
strictly section-ordered mappings per instance. Constructors accept smaller
positive capacities; exceeding these internal ceilings fails explicitly. The
browser uses these ceiling values without preallocation. All proof bookkeeping,
section copies, guards and concurrent old/candidate facts share the prepared-fact
account above and its frontend parent. Exhaustion preserves unrelated valid
bindings; ambiguous repeated instances revoke the affected content's bindings.
These capacities do not qualify a backend, reserve target resources or change
any result-window representation bound.

### Per-pane operation invariants

These limits remain invariants rather than configurable budgets.

| Interest | Limit | Enforcement owner and replacement behavior |
|---|---:|---|
| Search/window interest | 1 outstanding/pane | Frontend pane owner supersedes old interest without destroying other consumers. |
| Detail/action-preparation interest | 1 outstanding/pane | Frontend pane owner supersedes old interest; stale completions cannot publish. |

### Measured metadata capacities

SE10 selects the following bounded profile for the implemented metadata pipeline.
The [recorded measurements](validation.md#se10-production-sizing--2026-11-30)
cover actual decoder, index, wire and frontend accounting. These are operational
capacities, not changes to the fixed representation maxima. They reserve nothing
in advance, do not imply that every maximum fits simultaneously, and never grow
in response to pressure.

| Setting | Default and constraints | Enforcement and failure |
|---|---|---|
| `TB_SYMBOL_DECODER_MIB` / `decoder_bytes` | 256 MiB shared worker decoder account. Environment accepts positive MiB; programmatic zero explicitly disables decoding. | Parent supplies the allowance; worker charges retained indexes, decoded inventories and concurrent construction. Resource Failure preserves independent frontend facts. |
| `TB_SYMBOL_DISCOVERY_ENTRIES` / `discovery_entries` | 64 retained or pending indexes, including detached indexes still pinned by queries. Environment accepts a positive count; programmatic zero disables dispatch. Requires positive decoder allowance, checkpoint bytes at least 2,048 and checkpoint steps exactly 256. | Parent/worker validate the profile. Saturation returns Resource Failure without implicit eviction; invalid configuration leaves the engine unavailable and GDB independent. |
| Per-inventory index | 32 MiB; 65,536 physical records | Index owner preflights all records and complete fields. Count or byte exhaustion fails construction without publishing a prefix. |
| Per-build decoded inventories and construction | 128 MiB | Build owner charges source inventories, graphs, text, line arenas, records and temporary replacement capacity within the shared decoder account. Cleanup precedes ownership release. |
| DWARF inventory | 64 section scopes; 4,096 units; 4,096 abbreviation tables; 262,144 DIEs; 1,048,576 attributes | Source owner bounds actual inventories and transitive dependencies. Exceeding any count fails the requested scope. |
| Semantic workspace | 4,096 scope nodes; 16,384 edges; 4,096 relationship nodes; 4,096 inline facts | Semantic/name/type producers validate caller capacities and reject exhausted work without partial publication. |
| Complete name text | 1 MiB per composed name request | Name producer bounds aggregate ordinary, qualified and linkage text; summaries never replace complete authoritative fields. |
| Line/path workspace | 131,072 entries; 262,144 fields; 262,144 rows; 65,536 files; 8,192 path bytes | Line/provenance producers grow actual arenas within these capacities and construction accounting. Paths exceeding a consumer limit cannot become truncated actionable arguments. |
| Callable details | 4,096 type nodes; 1,024 physical parameter records; 4,096 relationship records; 1 MiB signature text | Detail producers count artificial/object/variadic records and relationship work. Unsupported or exhausted details retain their typed outcome, never an invented signature. |
| Result plan | 128 inventory members; 1 MiB retained recipe/pattern bytes per owner | Frontend result owner checks complete captured membership and recipe ownership before replacing a plan. |
| Scope registry | 64 primary registrations; 128 concurrent captures | Scope owner rejects saturation without changing completed membership. |
| Evidence ledger | 16,384 facts; 64 builds; 256 claims/build; 256 dependencies/build | Evidence owner also enforces its subsidiary byte account; no dropped dependency or unsupported guarantee on exhaustion. |
| Companion relationships | 256 facts; 64 inspections; 64 attachments; 8,192 scopes | Companion owner bounds candidates and retained relationships within frontend/evidence/construction accounts. Primary admission survives companion failure. |

`policy.h` supplies inert discovery/callable recipes and frontend constructor
limits. Exact captures, provenance, section associations, descriptors and semantic
selections remain explicitly supplied by callers. These internal startup inputs
can select other positive capacities before creating owners/requests; no public
SDK, stable configuration ABI or new command-line setting is introduced. Only
the two named environment settings above configure decoder/cache allowances.
Smaller generic checkpoint settings remain available with discovery disabled.
The accepted 64 KiB/256-step checkpoint maxima remain unchanged.

Decoded source/semantic/line workspaces are retained within their build's
construction account while needed, then retired. Reusable completed indexes have
separate bounded ownership; there is no additional unaccounted decoded cache or
automatic search-plan cache. A new helper has no indexes until explicit work is
submitted. Cold construction can be expensive even when windows are fast.

Count bookkeeping, retained capacity, owned strings, references and concurrent
old/candidate/temporary storage. Charge shared allocations once. Every allocation
has an accounting owner and checked reservation/release. Parent jobs/interests,
completed results, wire buffers and control storage retain their existing bounds;
worker index entries include pending construction and pinned detached entries.
Evidence dependencies, scope members, companion iterators and result recipes
have finite count/byte bounds. No auxiliary collection bypasses its owner account.

Budget `peak` records the greatest successful charged reservation since account
initialization, propagated through ancestors; releases do not erase it. Failed
reservations do not alter it. A reservation followed by failed allocation can
contribute to this accounting peak. Allocator internals, libc/tool overhead,
filesystem backing and total process RSS are not represented by this number.

The private interactive `DISCOVERY_USAGE` request contains exactly one nonzero
big-endian u64 expected helper generation. Its 88-byte `TBDM` version-1 reply has
an eight-byte magic/version followed by ten big-endian u64 values: generation;
decoder limit, used and peak; total retained/pending entries; lookup-eligible
entries and index bytes; worker control limit, used and peak. A generation mismatch
is Stale; malformed framing fails explicitly. The snapshot is constant-time,
performs no filesystem discovery and grants no metadata or action authority.
Detached-but-pinned indexes remain in total ownership even after removal from
lookup. Frontend/helper usage getters separately report their existing accounts.
Existing acquisition/ELF replies and discovery-build schemas are unchanged.

| Timing boundary | Default | Enforcement and failure |
|---|---:|---|
| Cooperative service slice | 5 ms target | Helper yields; parent supervises independently. |
| Cancellation checkpoint | At most 64 KiB inspected or 256 bounded steps | Helper checks at whichever threshold is reached first; parent escalates unresponsive cancellation. |
| Helper startup | 3 s | Parent startup timeout and supervised cleanup. |
| Queue wait before first service | 30 s | Parent fails unserved operation explicitly. |
| Ready-index window/details | 5 s | Parent operation deadline; preserve valid old window. |
| Heavy acquisition/index/query/reconstruction | 120 s from first service | Parent absolute deadline, never extended by progress. |
| No meaningful progress | 5 s | Parent watchdog; fail stalled operation and supervise helper as needed. |
| Cancellation grace before TERM | 250 ms | Parent signals verified helper after grace. |
| TERM grace before KILL | 250 ms | Parent escalates, then confirms reap before replacement. |

All timing settings are startup-configurable and parent-enforced with monotonic
time; cooperative targets also require helper checkpoints. Raising a setting
never makes progress heartbeats sufficient or permits replacement before reap.
The SE11 frontend also uses the configured ready-operation interval for each
bounded exit-cleanup drain and helper-reap wait. Expiry reports unconfirmed
cleanup and the retained namespace after terminal restoration; it never releases
charges or claims file removal/reap without confirmation.

### Available startup configuration

The helper and artifact managers read these environment settings once during
frontend initialization.
Values are positive decimal integers with no sign or whitespace. MiB uses binary
units; time settings use milliseconds and are converted with checked arithmetic.
Invalid settings leave the Symbol Engine unavailable with a diagnostic; ordinary
GDB workflows remain available. Configuration neither starts the helper nor
changes the fixed representation constraints.

| Setting | Policy and supported range |
|---|---|
| `TB_SYMBOL_FILE_MIB` | Per-file logical admission ceiling above; positive checked `uint64_t` MiB, no larger than aggregate admission. |
| `TB_SYMBOL_ADMISSION_MIB` | Aggregate logical admission ceiling above; positive checked `uint64_t` MiB; includes pending reservations and cached backing. |
| `TB_SYMBOL_FRONTEND_MIB` | Combined frontend storage ceiling above; must fit `size_t` and the initial bookkeeping. |
| `TB_SYMBOL_IPC_MIB` | IPC ceiling above; must accommodate worker/transport bookkeeping and not exceed frontend storage. |
| `TB_SYMBOL_DECODER_MIB` | Explicit helper decoder allowance; see [measured capacities](#measured-metadata-capacities). |
| `TB_SYMBOL_DISCOVERY_ENTRIES` | Explicit helper index capacity and composed-producer constraints; see [measured capacities](#measured-metadata-capacities). |
| `TB_SYMBOL_JOBS` | Underlying-job ceiling above; 1–64. |
| `TB_SYMBOL_INTERESTS` | Consumer-interest ceiling above; 1–128. |
| `TB_SYMBOL_CHECKPOINT_BYTES` | Work-byte allowance; 64 bytes through the checkpoint maximum above. The generic minimum accommodates a fixed ELF header/hash block; discovery requires the [composed-producer profile](#measured-metadata-capacities). |
| `TB_SYMBOL_CHECKPOINT_STEPS` | Work-step allowance; 1 through the checkpoint maximum above. The scheduler can supply a smaller allowance to reserve bounded control work; discovery requires the [composed-producer profile](#measured-metadata-capacities). |
| `TB_SYMBOL_SLICE_MS` | Cooperative service slice above. |
| `TB_SYMBOL_STARTUP_MS` | Helper startup deadline above. |
| `TB_SYMBOL_QUEUE_MS` | Queue wait before first service above. |
| `TB_SYMBOL_READY_MS` | Ready-index window/details deadline above. |
| `TB_SYMBOL_HEAVY_MS` | Acquisition/index/query/reconstruction deadline above. |
| `TB_SYMBOL_PROGRESS_MS` | No-meaningful-progress deadline above. |
| `TB_SYMBOL_CANCEL_MS` | Cancellation grace before TERM above. |
| `TB_SYMBOL_TERM_MS` | TERM grace before KILL above. |

These are ceilings/allowances, not reservations. The frontend root also contains
helper IPC, scheduler/job metadata and frontend ownership bookkeeping. The worker
IPC account includes its job/scheduler bookkeeping, request copies and transport
storage. Small protocol-control buffers are owned and charged at channel creation,
so cancellation and failure acknowledgements need no later allocation. Decoder,
index/cache, evidence and publication profiles follow the measured policy above.
Prepared-fact and consumer integration retain their later gates; configuration
alone does not establish implementation or acceptance.

## Consumer integration and live actions

### Source, Disassembly and exact locations

Source navigation uses exact native CU/file/line provenance with explicit path
mapping and ambiguity handling. Recorded Source browsing may proceed without
checksum verification when clearly labelled. Verified correspondence concerns
the exact displayed source bytes and expires when those bytes change. Respect
existing limits such as Source path length; never truncate into an actionable
argument.

F07 includes native Source action parity: exact compiled-location breakpoints
and run-to. Multiple compiled locations form a managed set with per-member
status; report and reconcile partial backend mutation. Nearby compiled-line
proposals need explicit confirmation. Ignore counts apply per selected location.

Disassembly requires an explicitly selected supported code location and current
runtime mapping where necessary. Reuse bounded instruction requests. An inline
range is not proof of a standalone entry point; navigation never changes PC.

### Inert symbol-bound intent and location resolution

Introduce discriminated native Watch definitions and Memory drafts retaining
exact identity, context and resolution requirements. Transfer performs no
evaluation, `-var-create`, target read, execution or refresh. Ordinary expression
Watches retain their behavior; the Watch pump must recognize native definitions
and never route them through ordinary expression handling.

Supported pending intent may exist before runtime binding. Initially unsupported
profiles, including TLS and ambiguous repeated-load targeting, stay explicitly
unavailable. Failure preserves exact intent with no bare-name fallback.

Initial data locations are exact standalone `DW_OP_addr`, exact standalone
`DW_OP_addrx` with validated CU-relative address-table dependencies, and supported
ordinary ELF-defined data storage. Never ignore trailing operations.
`DW_OP_constx` is not a location because it yields an address-sized value.
Reject unsupported relocations, special ELF storage, missing dependencies and
ambiguous runtime instances.

Artifact and runtime addresses are separate. Establish appropriate section/
segment mapping, not a universal relocation delta. User-reviewed mappings stay
distinct from backend-verified mappings and participate only in the selected
supported profile with independent artifact correspondence and current instance
evidence. No implicit GDB `file` or `symbol-file` reload.

### Runtime-preparation foundation (SE12)

`symbol/record_prepare` prepares an exact selected physical definition over the
same frozen inventory used by discovery. The private `RECORD_PREPARE` helper
operation borrows the existing BUILD recipe without adopting an index. Its
complete, fixed-size receipt identifies the open context, content, record,
allocated storage section, artifact address and any selected address-table entry.
Preparation reuses semantic context, unique attribute lookup, direct code
attributes and CU-specific table binding; it does not evaluate a general DWARF
expression. Missing locations, unsupported forms/storage, ambiguous sections,
applicable retained metadata relocations and malformed input cannot supply a
location. A DWARF address alone does not establish the object's byte size; zero
extent remains explicit until a consumer validates the representation and size.

`prepare_results` validates the complete receipt, captured selection and matching
helper retirement before creating scoped location evidence and atomically
replacing the pane's prepared fact. Details and action preparation share one
outstanding pane slot. Busy, cancellation, allocation failure and stale work
preserve independently valid prior facts. Artifact closure drops pane ownership;
external consumers release their own retained facts after outstanding operations
retire. No unchecked prefix is published.

`prepared` owns immutable, action-specific facts for recorded Source,
Disassembly, breakpoints, Watches and Memory. Source retains the exact physical declaration owner, chosen
full path/line and derivation identity; code/data actions retain the physical record and
artifact storage coordinates. Evidence dependencies remain current independently
of helper/cache lifetime. Source browsing does not acquire compiled-location
breakpoint or run-to authority. Native scalar representations, Memory drafts and
managed live Source actions retain their consumer gates.

`runtime_images` owns copied, revocable receipts from qualified runtime adapters.
Each receipt separates artifact correspondence, selected-instance evidence and
section-mapping evidence, with explicit reviewed or backend provenance. Mappings
must be nonoverlapping, complete for the selected footprint and tied to the same
process/target/image epochs. Different sections may have different relocations;
there is no image-wide bias fallback. Repeated-load ambiguity revokes affected
bindings. Receipt shape checks do not independently validate the external claims.
The initial owner starts empty: legacy libelf/procfs navigation trust, a pathname,
a build ID or a successful artifact open cannot populate it as qualified evidence.
Backend/profile qualification and the live consumer's proof producer remain
required before dispatch is available.

Session stamps capture debugger session/stop/context generations, connection,
target-configuration and image/loader revisions. They deliberately select no
runtime instance. Resume, frame/context changes, loader notifications,
configuration changes, disconnect and artifact closure cannot silently retarget
an existing prepared dispatch. A qualified adapter checks its current proof
owner and combines the stamp with the exact selected instance. Offline facts
survive session disconnection while their artifact evidence remains valid.

`runtime` checks the entire selected footprint against that section mapping.
Watch reads require a validated nonzero object extent and an exact-size request;
Memory ranges retain their separate explicit range contract. A retained dispatch
guard rechecks current facts, proof ownership, context and the consumer's explicit
authorization at admission and immediately before the controller transmits the
first command byte. Revocation before transmission completes the request as
stale without sending a prefix. The guard pins its proof owner and exact,
nonreused published receipt: withdrawal followed by an otherwise identical
publication cannot revive the old guard. Owner destruction refuses outstanding
guards. An already partially written command remains
indivisible; normal generation, reply-integrity and mutation-reconciliation
contracts still apply. Guard construction, preparation and binding perform no
debugger operation and grant no access permission.

### Native Watch implementation (SE13)

The Watches model distinguishes ordinary expressions from exact native definitions.
Symbols **Options → Selected data to native Watch intent (no read)** prepares the
selected record and opens the existing destination review. Confirming retains its
physical identity and action-specific evidence, reveals Watches and selects the
new row. It performs no debugger request. Selection or query replacement cancels
obsolete preparation; missing scalar support retains unread intent without a
name-based fallback. Offline Watches display this intent without a GDB session.
The ordinary expression pump never evaluates a native definition.

`scalar_type` follows validated variable/type relationships, qualifiers and enum
underlying types over the captured inventory. It copies complete scalar layout,
const qualification and enumerator names into an independently retained prepared
fact. Pointer metadata describes the pointer object; pointee types are not read.
The initial profile has these fixed representation constraints:

| Representation | Bound and failure behavior |
|---|---|
| Complete scalar storage | 1, 2, 4 or 8 octets; binary32/binary64 use 4/8; other layouts unsupported |
| Type path | At most 32 exact physical records; cycles malformed; excess unsupported |
| Direct layout/constant lookup | At most 16 attributes per examined DIE; excess unsupported |
| Enum inventory | At most 64 values, each with a complete name of at most 127 raw bytes; excess unsupported |
| Edit text | At most 127 bytes, parsed completely; invalid/unrepresentable input cannot mutate storage |
| Scalar preparation receipt | Exactly 10,488 bytes; ordinary location receipts remain 192 bytes; malformed or incomplete receipts publish nothing |
| Formatted native value | At most 1,023 bytes; shorter row summaries explicitly mark truncation; Details retains the complete bounded value |

These schema bounds do not raise the existing frontend, evidence, construction,
prepared-fact or IPC ceilings. The frontend charges the complete shared Variables
model allocation once, including its native bookkeeping, rather than charging a
fictional field-only allocation. Insufficient capacity leaves the engine unavailable
without disabling ordinary GDB workflows. The helper and frontend reserve actual owned
allocations, including copied enum names and type dependencies. Scalar evidence
is scoped to the exact examined records, not an artifact-wide type claim.

`native_watch` implements the explicit byte read/edit consumer behind a qualified
adapter. The adapter must provide a current selected-instance receipt, complete
ordinary-memory footprint, separately established representation and operation
permission. DWARF floating encoding and width identify a candidate; they do not
prove IEEE storage. Signed storage requires two's-complement evidence, and
pointer-object values require the supported pointer representation. The frontend supplies the explicitly bound
[local main-image profile](#local-native-main-image-binding) below. Unsupported
profiles retain intent without live Read/Edit. Legacy image/procfs navigation
trust does not provide runtime or representation evidence. Consumer implementation
and profile verification remain separate from F07 acceptance.

Explicit Read dispatches only `-data-read-memory-bytes` for the exact object.
Admission and final transmission check evidence, representation, mapping, context
and access permission. Reply tuples must provide unique fields and exact,
ordered, nonoverlapping complete coverage. Rejected, partial, stale or malformed
replies cannot publish a fresh value. Raw bytes remain separate from formatting;
representation or receipt withdrawal makes the sample stale. Formatting sends
no MI request and never dereferences a pointer.

Review/Apply writes exactly the supported object bytes with the existing shared
mutation interlock. Review captures thread lifetime, frame, location, receipt and
representation; dispatch rechecks them. An acknowledgement requests no read.
The user explicitly Reads again to verify bytes. Uncertain writes retain the
quarantine until explicit current-byte verification and reconciliation; unresolved
completion requires session replacement. Cancellation cannot undo a dispatched
mutation, and nothing automatically retries it.

The decimal codec uses bounded integer arithmetic, direct target-precision
nearest-even rounding and round-trip scientific presentation (up to 9/17 decimal
digits). Finite overflow is rejected; very small finite values round to signed
zero when appropriate. Explicit infinities and canonical typed quiet NaNs are
accepted. Sampled NaN sign, payload and signaling/quiet bits remain visible and
unchanged by formatting. Enum edits accept exact names or storage-representable
integers; unnamed values are labelled without claiming source-language validity.

Session shutdown retains native selection intent while revoking live state.
Saved native definitions use the separate inert [SE16 schema](#inert-native-setup-compatibility-se16).
Ordinary definitions and their identities remain compatible; a native label is
never restored as an ordinary expression.

### Native Watch reads and edits

The selected adapter obtains an explicitly authorized bounded object-byte range
through MI; project-owned code decodes and presents scalars locally. Before
dispatch establish exact location, supported representation, object size,
complete footprint, current context and access authorization. Validate reply
coverage, integrity and generation; retain raw bytes separately. Formatting
never causes debugger requests or pointer dereference.

Initial common scalars include validated integers, booleans, enums,
pointer-object values and IEEE binary32/binary64. Extended80/binary128 need
separate gates. Editing uses explicit Review/Apply and separate explicit byte
verification, preserving mutation interlocks, uncertainty/quarantine and no
automatic retry.

Enums accept names and other representable values; label unnamed values and
distinguish source-language validity from storage representability. Floating
editing uses direct target-precision nearest-even decimal conversion, rejects
finite overflow, supports explicit infinities and a documented canonical typed
NaN, and preserves raw bits of supported exceptional representations. Locale and
host rounding mode cannot silently change results.

### Native Memory implementation (SE14)

The Memory model owns a separate draft for each workspace pane. A draft is empty,
an ordinary text expression or an exact native selection. `tb_memory_draft_expression`
and `tb_memory_draft_native` perform no evaluation, target read, refresh, binding
or consent change, including while running. They do not replace the displayed
sample. Native drafts retain full physical/context identity independently of a
label, helper lifetime or current runtime instance. Labels are bounded presentation
text and are never submitted as expressions. Pointer transfer means pointer-object
storage; it never requests the pointee.

Symbols offers **Selected data to Memory draft (no access)**. Native Watch row
actions offer **Copy native object storage to Memory draft (no read)**. Both reuse
the destination review, reveal hidden/minimized destinations and retain the exact
source selection. Review captures destination draft revisions; changed source
identity or destination draft requires a fresh review before replacement. A native
Watch's location evidence can derive Memory intent without adding type, binding
or access claims. Failure retains the previous draft and never substitutes a name.

The field renders native labels as placeholders. Editing text replaces the native
draft with ordinary text; cursor movement does not. Placeholder text never enters
the buffer, command or history. Header and cached Details distinguish unapplied
draft identity from the displayed configuration and previously read bytes.

**Go** is a separate deliberate operation. A qualified metadata-only adapter must
supply current artifact correspondence, one selected instance and a complete
section mapping. The existing Memory ordinary-region/access-range policy must
independently authorize the entire requested range. Native reads cannot clip a
request to a shorter authorized prefix or use generic bytes across declared MMIO.
Admission and final transmission recheck exact evidence, instance, target/context,
view revision, address width and complete authorization. The
[local main-image profile](#local-native-main-image-binding) supplies mapping evidence;
missing evidence leaves Go unavailable without expression fallback.

Native Go uses the existing Memory scheduler, controller, bounded byte read and
presentation. Reply fields must be unique and provide ordered, complete coverage;
malformed, partial, stale or revoked replies cannot publish a fresh sample. Exact
facts and receipt ownership remain retained through request retirement. Native
samples are not stored in the ordinary address-only browsing cache. Relative
paging and native Memory byte mutation remain unsupported in this initial profile;
new drafts and explicit Go select another range. Ordinary Memory and independent
Stack clients retain their existing behavior. Explicit MMIO-mode selection retires
the active native byte configuration without granting consent or discarding its
separate draft.

The existing Memory range maximum remains 1,024 bytes across at most 32 workspace
pane drafts. Complete draft labels/text are limited to 255 bytes; over-limit
replacement fails rather than truncating actionable input. The frontend charges
the full shared Memory model allocation once; prepared facts, copied evidence and
runtime guards use their existing accounts. No resource ceiling is increased.

Session shutdown retains native drafts while clearing adapters, runtime addresses,
samples and permissions. Ordinary definitions retain their prior reset behavior.
Saved Memory and Watch intent uses the separate [SE16 schema](#inert-native-setup-compatibility-se16)
and explicit reassociation. A native label or resolved live address is never
serialized as an ordinary expression.

### Memory drafts and saved setups

Add a genuine draft-only API. `tb_memory_address()` currently triggers refresh
and cannot serve this transfer contract. Pointer transfer selects pointer-object
storage, never the pointee. Keep pane-local drafts and existing destination
selection patterns. Replacing an existing draft needs explicit review.

Go is a separate explicit operation establishing current resolution and complete
range authorization. Transfer grants no ordinary-memory or MMIO consent.

Version saved native symbol-bound entries separately from ordinary expression/
address entries. Persist inert selection intent and sufficient exact provenance
for explicit reassociation; never restore runtime bindings, live addresses,
sampled values or permissions as authority. Reload causes no implicit discovery,
companion admission, resolution or target access. Missing/changed/ambiguous
artifacts stay visibly unreassociated. Native Source/breakpoint intent needs
compatibility handling; temporary run-to state is not persisted.

## Guarded DSO breakpoints and Console 5A

Separate logical breakpoint intent from backend installations. The installation
ledger records exact frontend ownership, GDB process generation, native intent,
physical location, runtime instance, mapping and backend installation identity.
Only proven owned installations may be retired; unknown/ambiguous ownership
blocks the affected operation. Preserve unrelated breakpoints. Artifact closure
and DSO unload differ. Exact-address unload/reload behavior needs production
backend qualification; ordinary symbolic-breakpoint behavior is insufficient.

### Qualification and review

Process qualification is independent of the Console transaction:

| Process state | Meaning |
|---|---|
| Qualified | Guarded operations eligible subject to current evidence. |
| Suspended | Guard-relevant ownership or mutation uncertainty blocks unsafe operations. |
| Disqualified | Arbitrary Console transmission authorized; irreversible for this GDB process. |

A transaction separately captures exact command, review revision, consent,
retirement work and transmission authorization. Opening review queues/transmits
nothing, preserves qualification and pending work, retires nothing and leaves
unrelated debugging activity available. Always show, even with no installations:

> Sending an arbitrary Console command permanently disables the guarded native DSO breakpoint profile for this GDB process. Restoring eligibility requires an explicitly started fresh frontend-configured GDB session.

Relevant state changes make review stale; refresh before authorization. Declining
without guard-relevant mutation transmits nothing, retires nothing and preserves
qualification/pending work. Decline cannot erase independently arising mutation
or ownership uncertainty.

### Approved transition

1. Revalidate command, process identity, review revision and ordinary Console eligibility.
2. Fence incompatible new installations and revoke incompatible pending/prepared actions.
3. Reconcile dispatched mutations and late completions.
4. Retire only proven owned guarded installations.
5. Confirm the complete required retirement.
6. Irreversibly disqualify the process and invalidate incompatible authorization generations.
7. Only then authorize the captured arbitrary command for transmission.

There is no interval permitting a stale/concurrent completion to install another
guarded breakpoint after retirement. If the reviewed installation set changes
before control is established, refresh review rather than silently enlarging
retirement consent. After transmission authorization, enqueue failure,
cancellation or GDB command error cannot restore qualification.

Failed/uncertain retirement blocks Console transmission and unsafe guarded
operations, preserves exact intent and unrelated breakpoints, and reports known
outcomes/unresolved ownership. Require supported reconciliation or session
replacement. Cancellation after retirement starts is not rollback: never
reinstall or restore pre-mutation qualification merely because review closes.

### Central command provenance and running targets

Enforce policy at shared command admission and final pre-transmission validation.
Distinguish arbitrary user CLI from narrowly defined frontend-owned operations
with typed parameters and validated construction. Text, apparent harmlessness,
aliases and UI origin do not classify arbitrary commands; conversely, not every
`-interpreter-exec console` is arbitrary use.

The current inventory includes Console execution, session monitor/reset/halt/
resume/cleanup, Source substitution rules and explicit bounded MMIO monitor
operations. Each retains its own authorization, context and invalidation
contract; an “internal” label is insufficient. Generic CLI without required
provenance/authorization is rejected. New entry points share the same boundary.
Preserve `--nx` and auto-loading protections before ELF load. Arbitrary Console
authorization disqualifies even before the first guarded installation.

With zero guarded installations, apply ordinary Console eligibility and
irreversible process disqualification. With installations, require safe confirmed
retirement under the current backend profile. If it cannot be established while
running, refuse transmission, require an appropriate stopped state and explicit
retry. Never implicitly interrupt, resume, reconnect or restart for retirement.
Only an explicitly started fresh frontend-configured GDB process can requalify;
reconnect, reset, symbol reload and configuration checks cannot.

## D04: bounded MI rejection recovery

Keep normal parser limits: **1 MiB record, 16,384 values, depth 64**. For explicitly
eligible oversized correlated results, add a separate non-tree validator:

| Recovery boundary | Limit |
|---|---:|
| Complete record, prefix included | 8 MiB |
| Syntactic values | 1,048,576 |
| Deadline from record's first byte | 5 s |
| Retired-correlation entries | 128 |
| Ordinary retention | 60 s |

The parser/controller enforce these limits independently of Symbol Engine
budgets. Pin active rejection proof within the history capacity. Nonfatal
rejection requires complete grammar, framing and trustworthy correlation; emit
one command-specific failure, never success or partial data. Malformed syntax,
excessive depth, allocation failure, uncertain framing/correlation or exhausted
recovery limits remain fatal. History exhaustion cannot evict active proof;
retired tokens cannot identify a newer request. Test arbitrary chunking, EOF,
partial records, exact/one-over boundaries and subsequent valid records.

Eligibility is explicit per command result. This is no general resynchronization
permission and does not weaken malformed asynchronous-record handling. No live
integration acceptance precedes D04 acceptance.

### Bounded rejection implementation (D04)

The controller opts in only Source file catalogs (`-file-list-exec-source-files`)
and disassembly (`-data-disassemble`) through `tb_gdb_request_rejectable`.
The generic request API and mutation/execution operations acquire no recovery
permission. The existing Code consumer accepts a typed `TB_GDB_REJECTED` failure,
retains its previous catalog/listing and never retries an oversized result through
another disassembly mode. Existing action and read authorization remain required.

Admission reserves one correlation entry before any request can be sent. Only a
fully transmitted, exact canonical token can pin an entry. Timeout/cancellation
retains eligibility for a still-unresolved reply for the interval above; unsent
cancelled requests release theirs. A complete valid normal or rejected frame
consumes its proof immediately, so successful traffic does not exhaust retained
history. A duplicate frame receives no recovery permission from the consumed
proof. Tokens remain monotonic within the debugger process.

A partially received eligible result keeps its entry pinned even if the request
times out and the ordinary retention interval expires. New admissions fail Busy
when no unpinned expired/free entry remains. No unresolved or pinned history entry
is silently evicted. A fresh process clears both parser state and correlation
history.

The parser records time from the first byte, including a fragmented numeric
prefix. The parent checks the absolute deadline even without incoming data;
progress does not extend it. Eligible records alone can grow the framing buffer
beyond the normal byte limit. Buffer capacity is retained for reuse and released
at parser teardown. These parser/controller allocations are independent of the
Symbol Engine accounts. They do not expand normal decoded-tree limits.

When ordinary decoding reaches a byte/value limit, a separate non-tree walk
validates the entire bounded record, preserving the same tuple/list/string and
breakpoint-script grammar. It allocates no names, decoded strings or value nodes.
Only a complete `done`/`error` result can be rejected nonfatally. Depth, escape,
framing, allocation, correlation and recovery-budget failures still close the
channel. Deadline checks bracket final validation. The bounded complete grammar
walk runs in the parser call; the recovery allowance is not a UI latency guarantee.

A live request receives exactly one correlated rejection with `EOVERFLOW` and no
record or partial data. If it already timed out, a valid late oversized result is
discarded under its pinned proof without a second completion. Missing or expired
proof cannot recover an oversized result. Ordinary asynchronous and uncorrelated
records retain fail-closed controller handling.

[Focused verification](validation.md#d04-bounded-mi-rejection-recovery--2026-12-02)
and [accepted host closeout](validation.md#d04-host-delivery-closeout--2026-12-02)
are recorded separately. Implementing D04 does not establish guarded
breakpoint/backend qualification.

### Native Source/actions and Console implementation (SE15)

The managed native breakpoint consumer retains exact prepared code facts and,
for Source sets, the originating Source fact. A qualified Source producer must
supply the complete compiled-row set for that exact file derivation; each code
fact needs complete location and compiled-row evidence. Descriptive signatures,
GDB name lookup and inline-range beginnings cannot supply a code point. A nearby
compiled line requires a separate confirmation against the retained Source
snapshot and current debugger context.

The supervised compiled-location producer reconstructs the selected physical
Source owner and complete CU line program. Full recorded path and explicit path
derivation select that file inventory; equal basenames or paths in other CUs do
not expand it. Source navigation may select a line outside the original function,
but every resulting action retains the original selection and exact line-program
row. End-sequence rows are excluded. Unsupported operation indexes, ISA variants,
applicable relocations or ambiguous executable sections produce no usable set.
The next compiled line is a proposal requiring the existing explicit review.

The versioned request/result schemas retain complete physical identities, section
extents, path and row inventory. Frontend publication waits for the matching
result and confirmed helper release, checks the current artifact and original
Source evidence, then prepares every member before replacing the old set. The
complete program and Source evidence are shared dependencies; each member owns
its location/row proof. This supports all 256 managed rows without increasing the
existing per-build evidence limit. A 257-row set fails without publishing a
prefix. Cancellation and resource failures preserve an independently valid prior
set; closure revokes its action eligibility. Bounded retirement remains charged.

The Source action explicitly starts this preparation. Completion rechecks the
pane identity, Source snapshot, selected line and complete captured live context
before proceeding. Breakpoint hardware choice is captured with the request.
Preparation alone performs no target access or breakpoint mutation. A changed
selection or stop cannot turn an obsolete completion into a new action, and an
open unrelated dialog is not replaced by an asynchronous nearby-line review.
Recorded source bytes and their checksum correspondence remain independent of
compiled-location and runtime evidence.

Logical intent and backend installations have separate lifetimes. The consumer
uses the existing 256-row breakpoint bound for both members and sets, with
bookkeeping, candidate replacements, retained facts and proof owners charged to
the shared prepared account. A complete backend inventory is required before
insertion. Each selected location is created disabled, configured and verified
before enabling; execution remains blocked until the complete managed set is
verified. Ignore counts apply independently to each member. Partial or uncertain
mutations remain visible and block execution until supported reconciliation or
session replacement. Only a correlated new root ID, absent from the captured
baseline and subsequently verified against its exact original location and
attributes, can be retired. Retirement verifies absence afterward and preserves
logical intent. Native installations cannot be imported as ordinary address-only
setup definitions.

Run-to uses the same managed installation process and an explicit selected
thread. Every intervening stop retires its owned set. Artifact/evidence withdrawal
and loader changes withdraw affected eligibility; loader notifications currently
conservatively retire guarded sets. There is no automatic reinstall or retarget.
Persistent installation identity can remain current while running, independently
of stopped address resolution. This metadata-only check grants no read or
execution permission. Every new guarded operation still requires stopped,
action-specific evidence and final transmission checks.

The controller owns the Console transaction and irreversible per-process
qualification. Interactive Send first opens review, including when no guarded
installation exists. Review alone leaves pending work and qualification intact.
Approval fences incompatible work, reconciles dispatched completions, retires
only proven installations and authorizes transmission only after confirmed
retirement. Declining before mutation preserves prior eligibility; cancelling
retirement does not undo backend changes or clear its fence. A later explicit
reconciliation can restore a merely suspended process after confirmed cleanup;
a disqualified process requires a fresh frontend-configured GDB process. Failed
enqueue after transmission authorization also leaves it disqualified. With
installed guards and a running inferior, approval is refused without interrupting
or resuming it. Commands in an already disqualified process retain ordinary
Console eligibility and the same central authorization path.

Generic interpreter execution is rejected. Typed frontend CLI operations cover
Source substitutions, session halt/resume/reset/cleanup and bounded MMIO reads;
they preserve their existing consent and context checks. Arbitrary Console text
cannot acquire those types through spelling, aliases or a UI label. Admission
and final transmission both enforce provenance. Structured execution also checks
current installation eligibility, so an already queued Continue cannot bypass
withdrawn evidence or a retirement fence.

Explicit native Disassembly uses the existing bounded instruction decoder and
D04 result-rejection path with a retained final dispatch guard. It requests at
most 256 bytes within the selected mapping, never evaluates a symbol expression
or changes PC, and retains a prior listing on failed/stale results. Further native
paging and refresh require a new explicit current selection. Returned instructions
and opcode extents must stay inside that exact range. A listing does not create
new per-instruction breakpoint/run-to facts; those actions remain unavailable
until prepared independently through Symbols/Source. Ordinary Code
navigation keeps its existing behavior.

The [local main-image profile](#local-native-main-image-binding) supplies exact code
breakpoint, compiled Source and Disassembly bindings. Other backend profiles
remain separate integration work. Authored proof producers alone
do not establish backend or physical-target qualification. The UI exposes exact code
preparation, native intent/status/retirement and the Console review; unavailable
profiles remain explicit. Native Source/breakpoint setup serialization uses the separate inert
[SE16 schema](#inert-native-setup-compatibility-se16), never saved live addresses.
The [verification procedures](testing.md#native-source-actions-and-console-se15)
and recorded results remain separate from F07 acceptance.

### Local native main-image binding

**Bind selected image to stopped native process** explicitly compares the retained
artifact with the selected process's actual executable and validates its complete
supported section mappings. It performs no target-byte read, expression evaluation,
symbol reload or artifact discovery. Transferring intent does not initiate binding.
The initial production profile is Linux x86-64, ELF64 little-endian System V/Linux
ABI version zero, ET_EXEC or PIE, with the frontend-configured all-stop GDB process.
The helper requires a non-release-candidate upstream-compatible Linux kernel 6.13
or later. Older and unrecognized releases fail unsupported: Linux 6.11/6.12 briefly
removed executing-file write denial before its
[upstream restoration](https://github.com/torvalds/linux/commit/3b832035387ff508fdcf0fba66701afc78f79e3d).
Downstream kernels must retain that protection contract; a version string is not
independent qualification of a modified kernel.
It covers the main executable, not DSOs, repeated-load selection, remote targets or
independent debug companions. Unsupported cases fail without name/address fallback.

The supervised helper pins process identity with a close-on-exec pidfd, opens the
actual executable through the captured proc directory, and reads complete bounded
maps and auxiliary-vector metadata. Paths in maps remain opaque. Kernel main-entry,
program-table coordinates and count must agree with the retained executable.
Every PT_LOAD is reconciled separately by file identity, offsets and complete
runtime coverage, including file-page tails and anonymous BSS. Additional mappings
of the same file outside that main-image footprint are rejected. Section mappings
require unique segment containment and exact file/virtual coordinates; mapping
permissions are intersected across the complete section, independently of ELF flags.

Executable comparison uses complete bytes, never inode/build-ID/digest shortcuts.
Its protection contract requires Linux execution write denial on the actual main
file throughout the captured all-stop interval and the already supported local
backing filesystem types. Remote, FUSE and unknown filesystems are unsupported.
Read-only descriptors, stable stat fields and successful comparison do not establish
that protection contract on other files or kernels. Process liveness and executable
identity are rechecked after comparison. The frontend independently rechecks the
artifact lease, work identity, helper generation/release and exact captured session,
stop and inspection context before atomic publication.

| Profile boundary | Limit and enforcement | Failure |
|---|---|---|
| Complete proc maps record | 8,192 bytes including newline; helper parser | Unsupported; no truncated record |
| Complete maps inventory | 4,096 ordered, nonoverlapping entries; helper acquisition | Unsupported; no prefix |
| Program-header inventory | 1,024 records; helper ELF profile | Unsupported; no partial mapping claim |
| Auxiliary vector | 128 complete 16-byte ELF64 entries, exact terminator/EOF; helper | Unsupported or malformed |
| Published section inventory | Existing runtime-image section ceiling; helper and frontend | No replacement on overflow |
| Request/result ownership | Existing helper, construction, prepared and aggregate accounts | Explicit exhaustion; retain independent valid proof |

These are fixed supported-profile bounds, not new startup-adjustable representation
limits. Existing operation deadlines and supervision apply. Arrays grow under
checked reservations; no complete-file buffer or new persistent cache is introduced.
The complete versioned result contains one main-image inventory; publishing a newly
selected section never discards other sections from that same accepted snapshot.
Positive frozen-backing integrity loss withdraws dependent content; changed live
process evidence does not invalidate unrelated offline metadata.

Native stopped dispatch eligibility expires after execution resumes. A new explicit
Bind revalidates the image for a new stop; changing inspection frames within that
stop can obtain a fresh exact-generation dispatch. An unchanged complete inventory
retains its immutable instance receipt and representation identity, preserving
owned installed breakpoints. Failed/cancelled candidates and resource exhaustion
cannot replace an independently valid receipt. Helper restart alone does not revoke
accepted frontend evidence. Process/configuration and loader epochs revoke binding
independently of disposable navigation-cache rebuilds. Arbitrary Console approval
irreversibly disqualifies this profile for that GDB process too.

The scalar adapter uses the selected System V LP64 representation profile with
validated DWARF sizes: supported 1/2/4/8-byte integers and enums, one-byte booleans,
eight-byte pointer objects and IEEE binary32/binary64. See the primary
[x86-64 ABI data-representation specification](https://gitlab.com/x86-psABIs/x86-64-ABI/-/blob/master/x86-64-ABI/low-level-sys-info.tex).
ELF width or host `sizeof` alone is not representation proof. Explicit Watch Read
covers exactly the object; formatting never dereferences pointers. Writes still
require Review/Apply and separate explicit verification. Memory retains its own
ordinary-range evidence/consent and MMIO policy; Bind adds no range grants. Exact
code actions retain the existing bounded Disassembly and managed-breakpoint guards.

The [native binding test](testing.md#local-native-main-image-binding) exercises an
actual supervised helper and GDB process. Its observations qualify only the tested
host profile; complete F07, other backends and physical acceptance remain separate.

### Inert native setup compatibility (SE16)

Saved setups can retain native Watches, pane-local Memory drafts, recorded Source
intent and managed breakpoint sets in a separate `native` object, version 1.
Ordinary setup fields keep their existing schema; legacy setups without the
object remain readable. Unknown versions, extra fields, invalid identities,
malformed fingerprints and invalid group references reject the candidate instead
of falling back to an expression or address record.

Each native definition retains its own setup identity, original artifact origin,
complete SHA-256 fingerprint and extent, physical record coordinates, exact
artifact-relative location requirements and applicable Source provenance.
Source intent also retains a reviewed local path mapping. Display labels are
presentation only. Watch formats, destination pane identities and per-member
breakpoint ignore/hardware intent are definitions; process-local content IDs,
backend IDs, runtime instances/mappings, resolved live addresses, sampled bytes,
scalar representation authority and access permissions are never serialized.
Temporary run-to sets are excluded.

The fixed native entry capacity is 640: existing limits of 64 Watches, 32 Memory
drafts, 32 Source previews, 256 breakpoint members and up to 256 corresponding
Source-support entries. The existing 1 MiB profile-file limit remains unchanged.
Capture checks the complete candidate before replacing native intent; invalid or
unavailable metadata and exhausted capacity prevent saving rather than publishing
an unchecked subset. A profile serialization/size failure retains the previous
file. The shared frontend account reserves native array capacity for the three
capture snapshots, two UI reviews and two temporary profile copies, together with
native reference bookkeeping and the selected-entry review. These capacities are
part of the existing aggregate ceiling, not an increased ceiling or RSS promise.

Reload restores native definitions as visibly **UNREASSOCIATED** intent. It does
not open artifacts, discover companions, run a search, resolve a location, create
a Watch backend object, read bytes or install a breakpoint. Existing ordinary
setup restoration remains independent. Restored unresolved native definitions
survive subsequent saves until explicitly removed. Skipping restoration and
confirming replacement discards hidden native definitions too; they are not merged
with the current setup. An unavailable saved destination pane
does not become a different pane merely because its ordinal was reused.

Reassociation requires an explicit current Symbols row or exact recorded Source
selection and fresh prepared evidence. Full origin, fingerprint, extent, physical
coordinates and action-specific metadata must match the reviewed definition.
A changed origin or differing metadata remains unreassociated; create a new
explicit intent if the old provenance no longer applies. The fingerprint is
review provenance, not byte-equality proof, canonical record identity or an
implicit relationship between open contexts. The user-selected current context
supplies new inert facts; the saved record supplies no continuing authority.

Matching and applying are separate actions. Review revisions and setup-owner
changes fence obsolete completions, independently of persistent setup IDs. Watch Apply adds only an unread
native definition and its format preference. Memory Apply explicitly replaces
only the reviewed destination draft, guarded by its revision; Go remains separate.
Source Open explicitly browses recorded bytes through the existing preview
consumer, without restoring previous source correspondence. Every member and
originating Source selection of a breakpoint set must be matched before its
separate Install action can use SE15's guarded installation contract. For a
Source-derived set, matching obtains the complete current compiled-location set
from the existing metadata-only producer and checks a one-to-one correspondence
with the saved members. Missing, extra or duplicate locations fail atomically;
a nearby-line proposal never substitutes for the saved compiled line. Installation
repeats this completeness check before any backend mutation. Saved point lists
alone cannot establish compiled-set coverage. Partial
matches, stale reviews, withdrawn evidence and unavailable profiles preserve the
intent without a fallback. Each member retains its own ignore count.

Active definitions continue to be captured from their owning panes. Removing an
unassociated saved definition does not alter unrelated live definitions or
backend installations. Associations retain bounded prepared-fact references and
are released when the intent disappears, a setup reloads or the frontend shuts
down. No runtime binding or permission survives through these references.

The [setup workflow](tutorial/16-profiles_and_saved_setups.md#reassociate-native-intent)
and [verification procedures](testing.md#native-setup-compatibility-se16) describe
these consumers. Full host validation, live-profile qualification, F07 acceptance
and the physical release matrix remain distinct gates.

## Implementation gates and dependencies

Foundation labels are independent of F IDs. Each implementation gate can use
several coherent commits with related tests/docs; review and acceptance remain
separate from implementation. This planning delivery contains documentation only.

| Gate | Objective and integration | Verification and failure boundary |
|---|---|---|
| D04 | `src/gdb/mi.c`, controller and headers: typed bounded rejection and correlation history. | Parser/allocation/controller cases; unsafe recovery still shuts down. |
| SE01 — bounded primitives | Independent checked readers, physical coordinates and streaming SHA-256. | Published vectors, fragmented input, endian/width, overflow, injection; failed hash yields no identity. |
| SE02 — helper boundary | Private early `src/main.c` entry, supervisor, scheduler and event-loop transport. | Fragmentation, FD hygiene, generations, fairness, saturation, stalls, death/reap; GDB independent. |
| SE03 — artifact ownership | Admission/backing manager over SE01–02. | Coherence grades, mutation, reservations, charges, deduplication, cleanup/cache transitions; preserve existing workflows. |
| SE04 — ELF foundation | Native sections/symbol decoder; preserve existing `src/model/images.c` libelf consumers. | Class/endian/special storage/malformed fixtures; no unsupported storage/code claim. |
| SE05 — DWARF structure | Units, abbreviations, forms and references over retained backing. | DWARF32/64, required forms, partial/type units, bounds, dependencies; no partial catalog. |
| SE06 — definitions/names | Roles, relationships, qualified names, signature subset, inline metadata. | C/C++ duplicates, cycles/conflicts, incomplete signatures, inline instances; preserve distinctions. |
| SE07 — source/ranges | Native line matrices and executable ranges; `src/model/code.c` contract. | Versions 2–5, duplicate CUs/basenames, headers, substitutions, checksums, disjoint ranges; explicit ambiguity. |
| SE08 — companions | Explicit local discovery/attachment and relationship ownership. | Debuglink/build-ID, missing/mismatched/malformed candidates, overlapping inventory, charges; primary survives failure. |
| SE09 — discovery/publication | Indexes, captured queries, match plans, evidence and immutable snapshots. | Filters before limits, reachability, representability, atomic combined scope, exact reconstruction, allocation failure. |
| SE10 — production sizing | Actual decoder/index/cache/evidence/schema costs under accepted budgets. | Native/embedded/pathological corpora, peaks, reconstruction/contention; fix outstanding limits before dependent acceptance. |
| SE11 — offline UI | Artifact browser, functional Symbols, bounded details, independent Source preview through TUI/layout. | 80×20, resize, keyboard/mouse/Vim/custom bindings, multiple panes, demo/historical states; editing/opening causes no discovery. |
| SE12 — runtime preparation | Facts, supported binding profiles, direct locations, final guards through session/image/context models. | Identity, mapping conflicts, addr/addrx/constx, stale dependencies/repeated instances; no fallback/reload. |
| SE13 — native Watches | Discriminated definitions, native bytes/scalars/editing in variables integration. | Inert transfer, authorized exact reads, scalar vectors, enum/float edits, explicit verification; ordinary Watch regression. |
| SE14 — Memory drafts | Draft-only transfer through `src/model/memory.c` and destination selection. | Zero evaluation/refresh/read, pointer storage, replacement, running/authorization checks. |
| SE15 — Source/actions/5A | Exact Source actions, managed breakpoint sets/run-to, DSO ledger, shared Console provenance. | State machine, ownership, running retirement, stale installs, alternate Console paths, unload/reload; unsupported profiles unavailable. |
| SE16 — setup compatibility | Versioned inert native intent in profile/setup capture/restore. | Explicit reassociation, missing/changed artifacts, schema/partial-save diagnostics and ordinary compatibility. |
| F07 acceptance | Accepted foundations integrated in six-root tiled workspace. | Complete consumer/safety matrix; foundations alone never complete F07. |

Dependencies follow capability need: SE03 uses SE01/02; SE04 uses admitted
backing; SE05 uses ELF sections/readers; SE06/07 use structural DWARF; SE08 uses
admission and validated primary relationships. SE09 consumes supported inventories
and evidence without initiating SE08 discovery. SE10 measures actual SE03–09
structures and blocks their dependent production acceptance, while allowing
implementation/measurement to proceed incrementally. SE11 consumes SE07/09/10;
SE12 consumes exact metadata plus accepted session/mapping evidence. SE13/14
require SE12; SE15 also requires SE07, D04 and backend qualification. SE16 follows
the accepted consumer-intent schemas. F07 requires all applicable gates above,
including native line and Source action parity.

Offline artifact inspection can be accepted before live resolution. Companion
work never implies automatic indexing. Deferred compatibility gates do not block
F07 outside the agreed envelope. F08 remains an independent globals/statics
consumer, not completion implied by F07. Classify consumer impacts as coupling
regression, semantic refinement, capability gap, genuine behavioral regression
or unsupported case; never weaken exact identities to fit inadequate consumers.

## Acceptance matrix

These are required future observations, not results of the planning delivery.

| Area | Required observations |
|---|---|
| Identity | Duplicate names, paths, DIEs, ELF tables and runtime instances never merge/retarget silently. |
| Validation | Unsupported coverage, malformed data, unexamined scopes and unresolved dependencies remain distinct. |
| Publication | Failed/cancelled/stale candidates preserve valid windows; invalid supporting facts withdraw. |
| Reconstruction | Captured scope, ordered identities and variable boundaries survive eviction/restart exactly. |
| Resources | Exact/one-over per-file, aggregate, subsidiary and replacement peaks; arithmetic and all retained storage accounted. |
| Concurrency | Maximum 32-pane workspace, independent state, shared construction, detach/replacement storms and Busy saturation. |
| Scheduling | Sustained interactive work cannot starve admitted construction; observable bounded cancellation/deadlines. |
| Process | Startup failure, blocked acquisition, crash, TERM/KILL, delayed reap; no replacement before reap. |
| IPC | Fragmented/adjacent descriptor frames, missing/extra FDs, truncation, close-on-exec, complete cleanup. |
| D04 | Eligible oversized valid correlated results recover only within envelope; unsafe cases close connection. |
| Actions | Recheck identity/evidence/context/authorization; restart-surviving facts remain dispatchable only while valid. |
| Console 5A | Decline, zero-installation warning, stale review, retirement failure, alternate paths, late installs, irreversible disqualification. |
| Running target | Proven safe retirement or refusal; no implicit interrupt/resume. |
| Scalar edits | Exact storage, unnamed enums, float rounding/exceptional representations and independent explicit verification. |
| Persistence | Restored intent inert; no discovery, binding, evaluation or authority restoration. |

### No unsolicited access

Instrument outgoing MI for opening Symbols, control edits, Search/filtering,
window navigation, selection/details, transfer, cancellation and reopen. These
paths must issue zero unsolicited `-var-create`, `-var-update`, child expansion,
runtime expression evaluation, target-byte reads, Memory Go/Refresh, writes or
inferior execution commands. Source browsing is metadata/file access. Explicit
Disassembly reads code only under its supported contract; native Watch Read,
Memory Go and edits have separate authorization paths.

Extend existing parser/controller, code, variables, memory, breakpoint, profile
and TUI harnesses in their separately authorized implementation gates. Use
[testing procedures](testing.md#planned-native-symbol-engine-verification) and the
fresh fortified baseline for implementation/test/build changes. Production
measurement must include actual serialization/schema ownership, decoder/index
allocations, cold/warm latency, cancellation, acquisition contention,
reconstruction and UI responsiveness. Earlier prototypes do not establish these.

### Manual F07 acceptance

1. Open a fixture with duplicate file statics and duplicate basenames.
2. Commit searches/filters and distinguish exact records and provenance.
3. Traverse all windows, including identical summaries and over 256 matches.
4. Open the selected definition and concrete supported code location in Source/Disassembly.
5. Transfer a supported variable to Watches without reading, then explicitly Read.
6. Transfer to Memory without evaluation/refresh; review the draft, then explicitly Go.
7. Exercise missing Source, ELF-only results, incomplete DWARF, unsupported locations and exhausted budgets.
8. Replace queries, close artifacts and restart the helper; check retained displays and exact reconstruction rules.
9. Exercise Console decline/approval, retirement failure and running refusal, preserving unrelated breakpoints.
10. Save/reload inert intent and explicitly reassociate it.
11. Repeat compact-terminal, mouse, keyboard, Vim, custom-binding and tmux workflows.

Remote MI/RSP envelopes need separate supported-profile evidence and prove no
physical bus width, transaction count or MMIO safety. Other GDB versions,
multithreaded loaders, remote configurations and physical STM32/ARM,
ESP32/Xtensa and ESP32/RISC-V boundaries remain unverified until their acceptance
work. Every release retains the existing physical/native regression matrix.
