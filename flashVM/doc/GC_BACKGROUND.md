# Background collection

[Русский](GC_BACKGROUND.ru.md) · [Collection modes](GC_MODES.md) · [Safe points](GC_AVM1_SAFE_POINTS.md)

FlashVM starts two native GC threads per runtime when the first context
submits an automatic collection. The tracing thread identifies unreachable
objects and cycles in a copied graph. The retirement thread frees object
storage and traced string buffers after their owner detaches them. Contexts
on the same runtime submit independent jobs to the two queues.

## Collection on the owner

The allocation threshold starts a snapshot at a safe point in AVM1, JIT or
the player. Automatic collection raises the threshold with the heap size. It
uses half the current object and traced-string records, bounded between the
configured threshold and sixteen times that value. This amortizes repeated
owner traversals of a large display tree. The explicit collection policy is
described below. One capture turn examines up to [`FVM_GC_CAPTURE_ROW_LIMIT`](../src/gc/background/background.h#L9) (128)
object rows and copies the references from up to [`FVM_GC_CAPTURE_ENTRY_LIMIT`](../src/gc/background/background.h#L10)
(2048) variable entries, such as properties and array elements. A row larger
than that entry limit is left for owner validation. The final turn also copies
the current roots. The worker traces the copied indices while ActionScript
can keep running. A paired player wakes when the candidate list is ready.

### Input and presentation

For contexts with a native wake, [AVM checkpoints](../src/gc/background/interactive.h)
defer automatic capture and acceptance while a script is running. An
allocation-free register loop can continue during deferred GC. The
[paired player](../src/styxrpc/player_loop.c) also defers on turns that
run a terminal handler, have queued input or await raster or drag results.
After presentation it requests a follow-up turn if necessary. Outstanding
renderer work already has a wake. Script checkpoints read owner state
without querying the worker queue.

Continuous allocations can still force a safe point. Before a snapshot
starts the fallback threshold is twice the current automatic threshold.
Once capture starts, one additional threshold of allocations above the
recorded debt permits mandatory progress. The limit counts allocations,
not bytes. Hosts without a wake retain their ordinary checkpoint policy.
With `FVM_PAIRED_FRAME_TIMING=1`, `FVM_PAIRED_GC_ACCEPT` reports the increase
in owner acceptance time since the preceding dispatch sample. The flags
describe the dispatch and view at sampling time. The first sample includes
work since movie creation.

### Acceptance

At an eligible safe point the context owner checks the current roots and
references from all objects outside the candidate set, including objects
created since capture started. This keeps late pins and writes valid and
recovers reachable candidates behind omitted rows. The worker returns
candidates in heap order for the owner to run ActionScript finalizers and
native resource callbacks. It skips object validation when there are no
candidates and no traced string buffers to sweep. The owner otherwise
checks reachability again when callbacks can change it. Then it removes
dead entries from the heap and gives their storage to the retirement thread.
Validation still scales with the current live graph.

The owner freezes the traced string count when capture starts. Each slice
copies up to 2048 numeric string descriptors in addition to the object
entries. The [trace worker](../src/gc/background/work.cpp) sorts offsets,
lengths and indices. The origin and string bytes stay with the owner.
[Lookup](../src/gc/mark_sweep/strings.cpp) handles interior views and the
terminating NUL in that index and a separate index for allocations after
capture started. Import rollback cancels capture before shrinking the table.
Explicit synchronous collection builds the entire index on the owner.

The built-in path hull and TextField destructors only release private
storage. The collector identifies their exact release callbacks and skips
the additional trace after these releases. One other callback in the batch
preserves the full additional trace for new references. Tests include mixed
batches, late roots and string views on both sides of the snapshot boundary.

An explicit `gc.collect()`, `gc.step()` above the threshold, or
[`FVM_GC_FULL`](../include/flashvm/gc.h#L26) runs one synchronous owner pass.
Suspension, a synchronous collection, context shutdown and a rolled-back
graph import cancel unpublished background work. Runtime shutdown drains the
retirement queue and joins both threads. Allocation or thread startup
failure during snapshot preparation uses the synchronous collector.
String buffer reclamation follows the [selected string mode](GC_TRACED_STRINGS.md).

## Observe a running player

Read `.state` on a [paired player](STYX_RPC_PLAYER.md). Counters describe the
current finished or pending work.

| Field | Meaning |
| --- | --- |
| `gc.workers` | Native lanes attached to this context, 0 before its first submission and 2 afterwards. |
| `gc.submitted` | Copied graphs this context queued. |
| `gc.completed` | Completed results committed to this heap. |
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
