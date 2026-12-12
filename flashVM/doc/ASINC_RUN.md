# Async.run(function[, ...args])

[Русский](ASINC_RUN.ru.md) · [Detached task guide](ASINC_TASK.md) ·
[Implementation](../src/standard/async_tasks.cpp)

Pass a same-context, serializable AVM1 function followed by up to eight
positional values. The call snapshots the environment and arguments as one
graph and returns a task object after starting an OS worker. Aliases and
cycles supported by the graph codec survive in the copy. The worker calls
the function with those values in an independent runtime. The copied graph has no pointer into the launching heap. Updates
made by one context do not change the other. Serialization and thread
creation errors are reported at launch. Unsupported entries include
native functions, functions with an attached native body, and captures
containing resources for which a detached copy is unavailable. A context
retains up to 32 tasks.

The owner can read primitive results through [poll](ASINC_POLL.md) and
request [cancellation](ASINC_CANCEL.md). If a worker returns an object,
its completion fails. The paired player provides [ordinary VFS](ASINC_VFS.md) with a private working directory. The worker has no movie timeline. Embed with [`fvm_async_install`](../include/flashvm/async.h#L15).

## AS3 in SWF 9

Use `flashvm.Async.run(entry, ...args)` with a package function, a static
method, or a closure over lexical activation slots. The return type is `flashvm.Task`, and
its `poll()` and `onDone(callback)` use `flashvm.TaskResult`.
The result contains `done`, `status` and `value`. A successful task can
return a primitive, a supported portable graph or a single live
[`Ref`](AS_VARIABLE_REFS.md#as3-in-swf-9). `Task.cancel()` requests cooperative
cancellation.
`flashvm.Async.post(callback, ...args)` schedules work on the owner and
returns an ID for `flashvm.Async.cancel(id)`. Callbacks run during the
owner's event pump. Unloading the movie stops its workers and drops their
pending callbacks.

The worker inherits the interpreter or JIT mode and receives its own heap,
ABC domain and background collector. Arguments and captured values use the
existing graph codec. Local queues and mutexes retain their native handles.
The worker's context releases any mutex it still owns when it ends.
A direct `Ref` argument, closure capture or return value retains a live cell.
In a standalone FlashVM the cell uses local storage. In an attached StyxRPC
session a reference issued by that session uses its existing lease.
Repeated occurrences of the same reference share one wrapper in the worker.
Place references in direct argument or capture slots. A graph may contain
snapshots of live slots. To open a private StyxRPC channel in the worker,
pass its `token` to `Channel(token)` while the issuing channel is alive.
Use [`Channel.open`](AS3_CHANNEL_OPEN.md) to enroll by name.
The worker sees scalar package globals and initialized scalar class fields
as of launch. Class identities and lexical scopes are rebuilt in its own
domain. A package slot and a static field containing a live `Ref` share
the lease with the same reference in a direct argument. A field holding an object owned by
the caller is inaccessible in the worker until it assigns a local value.
Pass portable object values explicitly or capture them in the closure.
Owner-only package object slots report [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) when read in a worker.
Bound instance methods require the owner's object and are unsupported as
worker entry points.

[AS3 worker implementation](../src/avm2/worker.cpp) ·
[Class snapshot](../src/avm2/worker_classes.cpp) ·
[Playback and cancellation test](../tests/avm2_async.cpp) ·
[Graph and live-reference tests](../tests/avm2_worker_values.cpp) · [AVM2 roadmap](AVM2_ROADMAP.md#5-flashvm-extension-parity)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_async_install` | function | [include/flashvm/async.h:15](../include/flashvm/async.h#L15) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
