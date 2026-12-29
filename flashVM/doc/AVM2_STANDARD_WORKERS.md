# Standard AS3 Worker and WorkerDomain (FP11.4)

[Русский](AVM2_STANDARD_WORKERS.ru.md) · [Roadmap R23](SWF13_3D_ROADMAP.md) · [Version gates](SWF17_SUBSET.md) · [Native Worker C API](../include/flashvm/worker.h)

FlashVM now has a first, bounded implementation of the standard
`flash.system.Worker` family. A worker runs another SWF in a native OS thread,
with its own runtime, context, GC, globals and application domain. This is not
an alias for FlashVM's Async, Limbo channels or native callback workers.
The root context owns the group; each participant has its own pinned facades
for the same group identities. No managed pointer is exchanged across heaps.

## Public API

| Trait | Contract |
| --- | --- |
| Worker.current, WorkerDomain.current | Read-only static properties, stable local Worker and WorkerDomain identities. |
| Worker.isSupported, WorkerDomain.isSupported | Read-only static Boolean; true in the primordial/standard child context, false in a detached FlashVM extension task. |
| Worker.isPrimordial, Worker.state | Read-only Boolean and lifecycle string; primordial is always running. |
| WorkerState.NEW, RUNNING, TERMINATED | Read-only strings `new`, `running`, `terminated`. |
| Event.WORKER_STATE | Read-only string `workerState`; dispatched on the local Worker object at an owner poll when its observed state changes. |
| WorkerDomain.[createWorker](AVM2_WORKER_CREATE.md), [listWorkers](AVM2_WORKER_LIST.md) | Create from a copied AVM2 SWF; snapshot running workers as Vector.&lt;Worker&gt;. |
| Worker.[start](AVM2_WORKER_START.md), [terminate](AVM2_WORKER_TERMINATE.md) | Asynchronous launch and cooperative stop. |
| Worker.[setSharedProperty](AVM2_WORKER_SET_SHARED.md), [getSharedProperty](AVM2_WORKER_GET_SHARED.md) | Bounded detached primitive/AMF3 exchange and channel tokens by counted string key. |
| Worker.[createMessageChannel](AVM2_WORKER_CREATE_CHANNEL.md) | Create a directional standard [MessageChannel](AVM2_MESSAGE_CHANNEL.md). |

Direct construction is forbidden. Admission is FP11.4/SWF17; older active
callers cannot use the new fixed traits or invoke a newer captured Worker
method. The shared native class table is used by the C99 compiler, but is
not a complete SDK member catalogue.

## Architecture, lifetime and limits

A successful create validates and retains a private canonical FWS image; the
source ByteArray may immediately be changed or collected. Start sets up a new
runtime with the caller's effective API ceiling and requested execution mode,
without copying host userdata or callback registrations. The thread runs its
own first frame and ticks/timer poll, with an approximately 5 ms idle wait
and a 50 ms upper bound on one sampled elapsed-time step. No rendering
surface or audio/camera device is attached. No application privilege is granted.

The group contains up to 16 identities including the primordial one, unstarted
and terminated records. IDs are not reused until successful main-movie
replacement or context destruction. The aggregate retained image capacity
and logical property/queued payload bytes are bounded by the local ByteArray limit.
Up to 64 properties per worker and 65536 bytes per key, string or AMF3 packet are admitted. Up to 64 stable channel IDs and 64 packets per channel.
These are implementation budgets, not historical Adobe limits. Each separate
runtime has its own configured memory budget; the aggregate bound is not a
limit on the sum of child VM heaps.

The native thread and shared record are protected by a portable mutex.
The owner polls and dispatches notifications; no guest callback or join is
performed under the group lock. Polls may coalesce rapid state transitions.
Termination is cooperative (execution work cancellation points and tick loop);
it is not a forced OS thread stop. A blocked external native call can delay
termination. Successful root replacement and destruction request stop on all
started records and join them before releasing shared storage. Stale facades
cannot address a new group. A failed movie load does not retire the group.

## Example and verification

In a SWF17 primordial program with an already loaded `swfBytes:ByteArray`:

```actionscript
import flash.system.Worker;
import flash.system.WorkerDomain;
import flash.events.Event;

var worker:Worker = WorkerDomain.current.createWorker(swfBytes);
if (worker != null) {
    worker.setSharedProperty("input", 42);
    worker.addEventListener(Event.WORKER_STATE, function(e:Event):void {
        trace(worker.state, worker.getSharedProperty("output"));
    });
    worker.start();
}
```

The child SWF's initialization can read `Worker.current.getSharedProperty("input")`
and publish an answer via `Worker.current.setSharedProperty("output", 84)`.
The example is illustrative; the executable test assembles original parent
and child ABC and verifies actual exchange, listener delivery, old-caller
denial, resource limits, GC, reload and cancellation in both execution modes.

Run `flashvm_tests_avm2_standard_workers`. [Regression](../tests/avm2_standard_workers.cpp) ·
[Dispatch](../src/avm2/standard_workers.cpp) · [Registry](../src/avm2/standard_worker_group.cpp) ·
[Launch](../src/avm2/standard_worker_launch.cpp) · [Transport](../src/avm2/standard_worker_properties.cpp).

## Remaining compatibility

Standard MessageChannel and callback-free AMF3 object copies are implemented in a bounded subset; see the [channel contract](AVM2_MESSAGE_CHANNEL.md). [Mutex/Condition FP11.5](AVM2_STANDARD_SYNC.md) are implemented. [Local ByteArray CAS](AVM2_BYTE_ARRAY_ATOMIC.md) is implemented; [Shareable ByteArray and cross-worker CAS](AVM2_BYTE_ARRAY_SHAREABLE.md) are implemented in a bounded subset; remaining raw consumers, shared Worker objects, aliased/externalizable AMF objects and nested shared channel tokens remain open. Only primordial creation/launch is supported; child-to-child
launch is refused. Shared property names require actual strings; arbitrary
guest object coercion is not implemented. Termination and event/error details,
historical SDK behavior, SWF18–20 and physical OS/backends need further tests.
AIR sandbox privileges and the AIR runtime itself are not implied.

Compare the historical public contract: [Worker](https://airsdk.dev/reference/actionscript/3.0/flash/system/Worker.html),
[WorkerDomain](https://airsdk.dev/reference/actionscript/3.0/flash/system/WorkerDomain.html).

Local AVM2 policy — [fvm_context_set_avm2_local_sandbox](FVM_CONTEXT_SET_AVM2_LOCAL_SANDBOX.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_set_avm2_local_sandbox` | function | [include/flashvm/avm2_api_profile.h:66](../include/flashvm/avm2_api_profile.h#L66) |
<!-- source-links:end -->
