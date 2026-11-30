# Background collection

[Русский](GC_BACKGROUND.ru.md) · [Collection modes](GC_MODES.md) · [Safe points](GC_AVM1_SAFE_POINTS.md)

FlashVM starts two native GC threads per runtime when the first context
submits an automatic collection. The tracing thread identifies unreachable
objects and cycles in a copied graph. The retirement thread frees object
storage and traced string buffers after their owner detaches them. Contexts
on the same runtime submit independent jobs to the two queues.

## Collection on the owner

The allocation threshold starts a snapshot at a safe point in AVM1, JIT or
the player. Each turn copies up to 128 object rows using slot indices. One
row can contain many references. The worker traces those indices while
ActionScript can keep running. A paired player wakes when the trace is ready.

At the next safe point the context owner checks the current roots and
references from all objects outside the candidate set, including objects
created since capture started. This keeps late pins and writes valid.
The owner runs ActionScript finalizers and native resource callbacks and
checks reachability again when callbacks can change it. Then it removes
dead entries from the heap and gives their storage to the retirement thread.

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

`gc_background` checks two concurrent context owners, late roots, callbacks
and cancellation. `gc_avm1_safe_point` checks scheduling and physical release
in interpreter and JIT modes. The paired desktop check with `--text` verifies
the two collectors while presenting 48 SVG scenes.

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
| `FVM_GC_FULL` | macro / define | [include/flashvm/gc.h:26](../include/flashvm/gc.h#L26) |
<!-- source-links:end -->
