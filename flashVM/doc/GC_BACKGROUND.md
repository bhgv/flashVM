# Background collection

[Русский](GC_BACKGROUND.ru.md) · [Collection modes](GC_MODES.md) · [Safe points](GC_AVM1_SAFE_POINTS.md)

FlashVM starts two native GC threads per runtime when the first context
requests an automatic or explicit full collection. The tracing thread identifies unreachable
objects and cycles in a copied graph. The retirement thread frees object
storage and traced string buffers after their owner detaches them. Contexts
on the same runtime submit independent jobs to the two queues.

## Automatic snapshot disposal (0.3188)

When the native lanes already exist, cancellation transfers a partial owner
draft or a completed snapshot to the trace lane via its existing queue link.
Cancellation during tracing revokes the native wake under the same queue
mutex; the running worker disposes of the snapshot on completion. Failed
results and an automatic acceptance allocation failure also use this path.
No additional allocation or wait for traversal is required; the queue mutex
only protects handoff and wake lifetime. A canceled graph is not traced twice
and its destructor never frees the borrowed live object or string addresses.

For an exact automatic result with no detached objects or strings, the trace
lane prepares a metadata-only retirement batch. The owner uses the same
nonblocking handoff as for a nonempty exact result. The allocation failure
path retains the existing fallback to owner validation, not owner disposal
of the completed graph. Before the native lanes have ever started, an
unsubmitted draft can still be destroyed on the owner.

[Regression](../tests/gc_explicit_retirement.cpp) observes physical snapshot
deletion, not merely submission counters. It covers a partial draft, a
completed cancellation, a rejected trace and an exact all-live receipt.
[Worker queues](../src/gc/background/workers.cpp) ·
[Automatic acceptance](../src/gc/background/accept.cpp).

## Manual callback remarks (0.3187)

All explicit full collections trace their initial complete snapshot on the
native GC thread, including contexts with weak observers, sampler or debug
bookkeeping. If the result cannot directly replace the heap tables, the
owner applies the certified candidate marks, runs owner-affine callbacks
and updates the owner-specific metadata. Following a finalizer, it captures
a new graph that keeps newborns; following arbitrary native resource
release, it also keeps previously marked objects. Both remarks are
classified on the trace worker, with original string marks reset or merged
according to the existing resurrection contract. The final sweep is not
performed before a successful remark. Trace failures return OUT_OF_MEMORY;
callbacks already executed cannot be rolled back. Consumed graph descriptors
are linked to the retirement batch without further allocation.

The explicit caller still waits; this is not an incremental, time-bounded
collection. Raw reference capture and owner bookkeeping/compaction remain
on the initiating VM thread; automatic acceptance of stale snapshots still
uses live-edge validation. The owner never executes native worker traversal
as a fallback in the explicit path. [Regression](../tests/gc_explicit_retirement.cpp)
checks thread identity, a finalizer that resurrects and changes roots,
newborn retention and weak observers.

## Manual snapshot trace (0.3186)

For an explicit full pass, the idle owner retains immutable heap and string
pages and captures other references, including rows too wide for an automatic
slice. The complete graph goes to the existing native trace lane. The
requester waits on the condition only; other owners and automatic submissions
do not wait for global quiescence. Where there are no weak observers,
sampling, debugger allocations or unreachable owner-affine callbacks, the
trace lane builds the replacement tables. The requester installs them
without marking the live graph, then awaits its retirement receipt.
Capture/trace allocation failure leaves the live heap intact; debt remains
for retry. An ineligible context or result still uses the owner-side
validation and callback path. Explicit capture is not bounded in total time
or memory; unversioned references are still copied on the owner.

[Regression](../tests/gc_explicit_retirement.cpp): suspended automatic mode,
mixed callbacks, wide unversioned rows, cycles, preserved interior string
views and physical retirement. The private manual trace/exact counters are
separate from automatic submissions and completions.

## Manual retirement (0.3183)

The explicit [full GC](GC_MODES.md) path still marks the current heap on
its owner, preserving finalization and resurrection semantics. It reserves
detached-object storage before callbacks and, for mixed batches, reserves
payload slots before detaching resources. Audited leaf payloads, object
shells and detached traced-string buffers are freed on the runtime's native
retirement lane. Arbitrary callbacks run on the owner; they can publish
new references, so a remark remains necessary. An allocation failure
reserving native payload slots reports OUT_OF_MEMORY, not synchronous
release of those payloads.

Only the explicit requester waits, using a condition and a receipt for its
own batch. A pending owner retirement batch goes ahead of it in the FIFO.
The worker frees outside the queue mutex, then signals the receipt; no
interval polling or wait for global quiescence. Context shutdown hands off
already detached, pending retirement batches the same way, without
changing destruction of still-live context objects. Automatic admission
continues to use nonblocking queue acquisition. Startup or batch allocation
failure is reported rather than silently reverting to owner-side frees.

[Regression](../tests/gc_explicit_retirement.cpp) observes physical object
and string deallocation on a thread other than the heap owner, alongside
owner-affine userdata, repeated collection and suspended automatic mode.

## Collection on the owner

Either allocation debt or possible object-reference loss debt starts a snapshot
at a safe point in AVM1, AVM2/JIT or the player. Automatic collection raises
the threshold with the heap size. It
uses half the current object and traced-string records, bounded between the
configured threshold and sixteen times that value. This amortizes repeated
owner traversals of a large display tree. The explicit collection policy is
described below. One capture turn examines up to [`FVM_GC_CAPTURE_ROW_LIMIT`](../src/gc/background/background.h#L9) (128)
object rows and copies the references from up to [`FVM_GC_CAPTURE_ENTRY_LIMIT`](../src/gc/background/background.h#L10)
(2048) variable entries, such as properties and array elements. A row larger
than that entry limit is left for owner validation. The final turn publishes
retained root versions and copies roots without versions. The worker traces while ActionScript
can keep running. A paired player wakes when the candidate list is ready.

**Reference-loss scheduling (0.3153).** A checked named or indexed property
replacement/deletion, an AVM2 local overwrite (including Kill), a PopScope,
or the removal of the final native pin charges one possible loss of an
object/metatable reference. Storing an unchanged reference or a plain
primitive does not charge it. A quiet host turn may admit one loss immediately;
hot execution still uses the adaptive threshold for pressure. An empty safe
point needs no heap walk. Each snapshot
consumes only the allocation and loss debt sampled at capture start.
Suspending automatic collection preserves both counters; explicit full GC
clears them. Legacy raw mutable maps, other native containers, strings and
every temporary frame exit are not yet uniformly covered by loss tracking;
their reachability checks remain unchanged. A single large retired graph
can still need an explicit full collection. This is still a coalesced graph
snapshot, not a fully incremental candidate collector. Failed automatic
capture/trace or retirement admission reports an error without a synchronous
whole-heap fallback, retaining work for retry. At this checkpoint explicit full GC and owner
validation/callbacks had not yet been moved off the owner (see 0.3183 below).
[Regression](../tests/gc_loss_debt.cpp).

**Dense reference loss (0.3158).** C root scopes and C API stacks track the
number of occupied object/metatable slots as values are stored and record
those remaining at unlink in constant time. AVM2 operand buffers do the
same and charge removed/replaced slots on mutation; indexed AVM2 Vectors
charge removed/replaced elements. Reversing a buffer preserves its count
and does not charge losses. No debt is written from a resource destructor;
a worker may destroy detached Vector storage independently. These are
possible losses, not a count of distinct unreachable objects. Legacy raw
roots and string-only values remain open; the owner still admits snapshots
rather than the workers processing exact candidate queues.
[Root and dense-storage regression](../tests/gc_root_loss.cpp).

**AVM2 activation root loss (0.3159).** Indexed locals, lexical scope slots
and enumeration receiver/key snapshots now use the same write-time reference
buffer as the operand stack. Parameter coercion keeps its input rooted
across a nested call and publishes the converted value through the checked
store. Scope clear on exception entry, cursor retirement and method return
all account for lost object/metatable slots; frame unlink needs no traversal
of its registers. Native x64 return/loop writebacks, including local aliases,
use the same store as the interpreter. Scalar-only frames do not charge
loss. Native/raw AVM1 frames, text-only loss and the candidate collector
itself are separate outstanding work. [Activation roots](../src/avm2/activation_roots.inc)
· [Regression](../tests/gc_root_loss.cpp).

**AVM1 register overwrite (0.3162).** The persistent bank's scalar and string
stores, interpreted StoreRegister/exception writes, Function2 preloads and
parameter aliases and JIT register/exception writes use one possible-loss
barrier at mutation. Repeating the same object or replacing a scalar creates
no debt; failed string adoption leaves the old root unchanged. Raw frame
unlink and external native writes remain open along with independent
candidate processing. [Regression](../tests/gc_root_loss.cpp).

**AVM1 operand and activation retirement (0.3164).** The interpreted and
native operand paths now account for explicit pop, shrink and replacement of
object/metatable slots. Pure reordering (Swap) leaves the debt unchanged.
Private operand/register arrays are charged once at invocation retirement,
not at the end of each nested structured block; the persistent register bank
is not retired. The script activation also records possible loss when its
construction roots unlink. These legacy vectors are still mutable: the owner
visits only the discarded suffix or the remaining slots on retirement, not the
heap. Arbitrary external native writes and string-only reference loss are not
covered, and this is not constant-time unlink for raw banks. Automatic tracing
and detached reclamation continue on the existing background threads.
[Raw root operations](../src/gc/common/raw_roots.hpp) ·
[Regression](../tests/gc_root_loss.cpp).

**Traced string ownership loss (0.3170).** The checked property, AVM1 raw
operand/register and AVM2 dense-root paths also account for a removed string
reference in traced mode. The address directory combines the exact-start
hash with an intrusive AVL range index using the same stable hash records.
A view anywhere in the allocation, including its terminating zero, retains
that allocation; replacing it with another view of the same buffer does not
charge loss. Foreign strings do not charge loss. The range lookup is bounded
by tree height and does not read the character bytes or traverse the heap.
Dense roots maintain a text-slot count even in arena mode, so switching to
traced mode does not require reconstructing those counts. A bulk unlink
still records debt in constant time; raw vectors visit only their retired
slots. The new fields increase per-allocation index metadata, but do not
require a second node allocation. The worker constructs its replacement
index, and detached buffers are freed on the retirement thread. Unchecked
raw native mutation, remaining root types and independent candidate tracing
are still outstanding; no new periodic collection trigger is introduced.
[Ownership index](../src/gc/common/string_ownership.hpp) ·
[Regression](../tests/gc_string_loss.cpp).

**Bulk owner table loss (0.3175).** Explicit clearing and staged replacement
of live Array base slots, StyleSheet, remote SharedObject, game-controller
identity caches, retained graphics paths/data and RTMP responders account
for removed object/metatable and owned text references before publication.
Replacement preserves unchanged references at the same key; repeated empty
clear, foreign strings and scalar changes incur no debt. The owner examines
only the table being retired, not the heap, and does not start collection or
allocate in the accounting helper. Detached worker cleanup and uncommitted
staging do not charge owner loss. Other raw replacement sites require audit.
[Helper](../src/gc/common/bulk_property_loss.hpp) ·
[Regression](../tests/gc_loss_debt.cpp).

**Native registrations and scheduled roots (0.3179).** Replacing a
function/constructor/stack/CFunction entry accounts for its displaced capture
and an invalidated cached wrapper, but not an unchanged capture. Successful
lease revocation accounts for the anchor, removed name/cache and previously
retained capture. Failed admission and repeat revocation do not create debt.
Cancellation of a scheduled call charges only its removed value slots. A
one-shot or self-cancelled timer keeps its active snapshot rooted across
callbacks, then records loss at unlink even if a callback already collected.
A still-scheduled interval retains the same values and does not charge for
the snapshot. These are owner-side accounting events; no tracing or
reclamation takes place in these helpers. The existing background lanes
still do tracing and detached release. [Native registration test](../tests/gc_native_registration_loss.inc)
· [Timer cancellation test](../tests/gc_timer_loss.inc) · [Reentry](../tests/timers_gc_reentry.cpp).

The owner publishes a stable prefix of heap handles and slot identities by
retaining one descriptor page. The tracing worker materializes its tables
from the prefix. Allocations append records, rollback restores the old prefix
and compaction updates the owner directory. The worker consumes opaque
addresses. If the optional directory is unavailable, the owner copies the
descriptors during the ordinary bounded scan.
[Descriptor pages](../src/gc/common/string_pages.hpp) · [Worker materialization](../src/gc/background/work.cpp).

### Input and presentation

For contexts with a native wake, [AVM checkpoints](../src/gc/background/interactive.h)
defer automatic capture and acceptance while a script is running. An
allocation-free register loop can continue during deferred GC. The
[paired player](../src/styxrpc/player_loop.c) also defers on turns that
run a terminal handler, have queued input or await raster or drag results.
After presentation it requests a follow-up turn if necessary. Outstanding
renderer work already has a wake. Script checkpoints read owner state
without querying the worker queue.

Native window input holds an [input scope](../src/styxrpc/player_view.c)
while it calls guest code. Automatic capture and acceptance defer throughout
that scope, including under allocation pressure. The dispatch loop can
advance GC after the scope closes. The owner still reads unpublished roots
and edges when it prepares a bounded slice.

Continuous allocations or reference losses can still force a safe point outside that scope. Before a snapshot
starts the fallback threshold is twice the current automatic threshold.
Once capture starts, one additional threshold of either counter above the
recorded debt permits mandatory progress. The limit counts events, not bytes. Hosts without a wake retain their ordinary checkpoint policy.
With `FVM_PAIRED_FRAME_TIMING=1`, `FVM_PAIRED_GC_CAPTURE` and
`FVM_PAIRED_GC_ACCEPT` report the increases in owner capture and acceptance
time since the preceding dispatch sample. The flags describe the dispatch
and view at sampling time. The first sample includes work since movie creation.
`FVM_GC_OWNER_TIMING=1` records each regular background acceptance separately.
`FVM_GC_OWNER` reports elapsed and owner CPU milliseconds and the elapsed
times for string indexing, validation, finalizers, resource release,
release revalidation and the two sweeps. A CPU value of
`-1` means the per-thread CPU clock is unavailable. `reused` counts skipped
published versions across all passes of that acceptance. `detached_payloads`
counts resources detached individually from a mixed batch. `queued` is the
depth of the requested callback verification, or zero when no follow-up
was scheduled from this acceptance. On a completed string sweep,
`string_slots` and `dead_strings` report the descriptor count at entry and
the number of buffers removed from the arena.

### Published reference versions

AVM2 locals, operands and lexical scopes maintain [reference pages](../src/gc/common/reference_pages.cpp)
on writes. Explicit C root scopes and pins publish through the same format.
[Domain state](../src/avm2/domain_references.cpp) publishes script slots,
primary class scopes and imported-domain edges. The owner checks the
domain's link and script value versions independently. It can reuse
the static links while tracing changed script values from their published
pages. [Typed Vectors](../src/avm2/vector_gc.cpp)
publish the managed components of dense elements, including string views
and primitive metatables. A small version stores one reference triple inline.
The owner retains a version at a safe point and the tracing thread resolves
its addresses against the sampled heap. The tracing thread reads neither
mutable VM values nor object fields. A writer copies only a shared radix
page it modifies, even when a background job still holds the previous version.

Ordinary named and indexed writes through the [property barrier](../src/gc/common/property_values.hpp)
also maintain versions. Internal MovieClip writes use checked stores for
common private fields, and reads can borrow a read-only value.
The [C argument stack](../src/capi/stack_c.cpp) and
[native callback leases](../src/capi/native_lease.cpp) publish root versions.
The [native registries](../src/gc/common/native_registry.hpp) publish captures
for functions, constructors, C stack callbacks and cached global Function
wrappers. Replacing a registration drops its previous capture and cached
wrapper from the next version. The worker walks published property and root
references. A table whose callers
receive mutable storage falls back to the owner visitor. AVM1 registers and
borrowed native frame values still use that visitor, as do versions disabled
by allocation failure or unavailable native atomics.

### Certified AVM2 collections

During an audited activation the interpreter and x64 JIT can put an exact
collection on the existing tracing lane. At an x64 scheduling point the
numerical leaf has written its results back to the tagged register homes.
Borrowed string and object values remain rooted throughout the leaf.
Checked numeric field stores and invariant string borrows preserve the
certificate.

The [positional slot handler](../src/avm2/activation_fixed_slot.inc) and
[script slots](../src/avm2/script.cpp) admit writes to existing mutable
unbound `*` slots or mutable `*` script slots. The
[write barrier](../src/gc/background/epoch.hpp) records the already rooted
input during capture. After publication these operations can copy references
already reachable in the snapshot. Empty `Object` literals can append up to
128 newborn objects with an existing rooted prototype. More than 2048
recorded reference writes, a larger tail, an omitted row, an opaque operation
or allocation of a managed string revokes the exact path.

The worker determines reachability and prepares replacement heap and string
tables. The owner installs them at a checkpoint and transfers the bounded
newborn tail without a liveness walk. The retirement lane frees the detached
shells, audited private geometry, TextField and Vector storage, string buffers,
and displaced versions. Submission, completion polling and retirement enqueue
try the queue once and retry on a subsequent turn if it is busy.

Weak observers, sampler hooks, debugger allocation records and arbitrary
finalizers or release callbacks still require regular validation. AVM1 and
host turns outside an audited activation also use that path.

### Regular acceptance

At an eligible safe point the owner checks current roots and the outgoing
references of objects outside the candidate set, including newborn objects.
For a retained row with an unchanged published version, the worker already
checked its object targets. The owner can skip the version when the worker
also found each string view within the sampled prefix. The same check applies
to published roots. The owner visits changed versions, unmatched string views
and sources without a version. This
protects late pins and writes and recovers candidates behind omitted rows.

The owner runs ActionScript finalizers and arbitrary native resource callbacks
for unreachable candidates. If a callback can publish references, an
event-driven Styx player keeps the remaining candidates in its heap and
queues a new worker trace. It releases already detached native resources
while the trace is pending. The worker starts with the previous survivors
and new allocations as roots. Only the original unresolved candidates
can be reclaimed by that follow-up. This also keeps an object alive when
a callback adds an incoming reference to it. After two requested traces,
another opaque callback in the same collection uses the owner fallback
to bound allocation debt. Explicit and unhosted collection retain their
synchronous callback validation.

The owner can accept an empty reclamation plan immediately
when every traced string is retained. A string sweep with all original
buffers marked skips arena compaction. An explicit pass skips the second
root walk when there is no possible finalizer.


The owner appends a buffer address and length to [descriptor pages](../src/gc/common/string_pages.cpp)
when it adopts a string. At capture it retains a fixed prefix in constant
time. The [trace worker](../src/gc/background/work.cpp) builds and sorts the
range index from those pages. It reads no string bytes or owner vector.
[Lookup](../src/gc/mark_sweep/strings.cpp) handles interior views, the
terminating NUL and a separate index for allocations after capture started.
An exact buffer address uses the owner's existing index. Interior views
use the sorted ranges.
Rollback restores the earlier prefix. An outstanding snapshot keeps its
own records even if the owner appends again. If native atomic references
are unavailable or page allocation fails, capture uses the bounded owner
copy. Synchronous collection builds its range index on the owner. Regular
compaction keeps the descriptor prefix before the first dead string and
rebuilds the suffix. Each live descriptor updates its stable address-index
entry directly. The owner unlinks dead addresses before returning to guest
execution. The retirement thread frees the extracted index entries, their
buffers and the replaced pages. The accepted graph's tracing tables also
go to the retirement thread when an acceptance produces a retirement
batch. Exact compaction builds replacement ownership tables on the
tracing thread.

A string-only stress run creates 160,000 buffers and keeps 22,625 in native
root scopes. Each Linux x86-64 Release build ran 13 alternating batches with
7 measured collections per batch. From v0.2927 to v0.2928, median owner string
compaction fell from 40.996 to 20.757 ms. The longest sample fell from
293.034 to 99.117 ms. Median total owner acceptance fell from 49.205 to
29.610 ms.

The retirement lane releases audited private resources. These include path
hulls, TextField, Vector, BitmapData, core-owned native lease records,
captured numeric indices, compiled RegExp patterns, plain native buffers
and the native holders for Test and Debug. In a mixed batch the owner clears
each audited shell at its original place in callback order and queues its
payload. A later callback may revive the cleared shell. Validation after
either a finalizer or a resource callback keeps rescued candidates from
the first pass and walks their current edges. It reuses unchanged worker
versions and keeps their string marks until the next collection.
Tests cover mixed batches, native stack roots, wide property tables and
strings allocated after capture started.

An explicit `gc.collect()`, `gc.step()` above the threshold, or
[`FVM_GC_FULL`](../include/flashvm/gc.h#L26) runs one synchronous owner pass.
Suspension, a synchronous collection, context shutdown and a rolled-back
graph import cancel unpublished background work. Runtime shutdown drains the
retirement queue and joins both threads. Failure of automatic snapshot
admission or worker startup is reported, not converted to a synchronous
full pass. Explicit full collection still runs on the owner.
String buffer reclamation follows the [selected string mode](GC_TRACED_STRINGS.md).

## AVM2 fixture

The AVM2 fixture keeps three distinct references in an operand, a local and
a domain slot during a numeric loop. It checks traced string reclamation and
both forms of acceptance. In six interleaved x86-64 Release runs per version,
each run detached 258 objects. The median of each run's longest acceptance
turn fell from 0.153 to 0.006 ms in the interpreter, 0.128 to 0.075 ms in the
legacy JIT, and 0.169 to 0.038 ms in the register JIT. Capture is measured
separately. This workload compares `8601ef223` with the exact path and does
not put a bound on pauses in a hosted movie.

[AVM2 fixture](../tests/avm2_background_gc.cpp) ·
[Write barrier and queue regression](../tests/gc_background_exact.cpp) ·
[Installed desktop replay](../../ide/as3/MEASURE.md)

## Observe a running player

Read `.state` on a [paired player](STYX_RPC_PLAYER.md). Counters describe the
current finished or pending work.

| Field | Meaning |
| --- | --- |
| `gc.workers` | Native lanes attached to this context, 0 before its first submission and 2 afterwards. |
| `gc.submitted` | Copied graphs this context queued. |
| `gc.completed` | Completed results committed to this heap. |
| `gc.exact` | Certified results installed without owner-side marking. |
| `gc.detached` | Objects removed from this heap and handed to retirement. |
| `gc.released` | Objects physically freed by the retirement thread across this runtime. |
| `gc.in_flight` | 1 during capture or while the owner awaits or holds a result, otherwise 0. |
| `gc.omitted_rows` | Object rows wider than the capture budget, counted across capture turns. |
| `gc.capture_owner_ms`, `gc.capture_owner_max_ms` | Total and longest owner turn in capture and submission, in milliseconds. |
| `gc.commit_owner_ms`, `gc.commit_owner_max_ms` | Total and longest owner turn in validation and commit, in milliseconds. |

Times are cumulative for the current context and use a monotonic clock.

`gc_background` checks two concurrent context owners, late roots, wide rows,
strings-only sweeps, callbacks and cancellation. `gc_avm1_safe_point` checks
scheduling and physical release in interpreter and JIT modes. The paired
desktop check with `--text` checks collection and reads the owner timings
while presenting 48 SVG scenes.

[Owner scheduling](../src/gc/background/background.cpp) ·
[Native queues](../src/gc/background/workers.cpp) ·
[Live heap verification](../src/gc/mark_sweep/collect.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GC_CAPTURE_ENTRY_LIMIT` | macro / define | [src/gc/background/background.h:10](../src/gc/background/background.h#L10) |
| `FVM_GC_CAPTURE_ROW_LIMIT` | macro / define | [src/gc/background/background.h:9](../src/gc/background/background.h#L9) |
| `FVM_GC_FULL` | macro / define | [include/flashvm/gc.h:26](../include/flashvm/gc.h#L26) |
<!-- source-links:end -->
