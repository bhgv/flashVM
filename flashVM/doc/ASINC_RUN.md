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
method, a bound method on a portable instance, or a closure over lexical
activation slots. The return type is `flashvm.Task`, and
its `poll()` and `onDone(callback)` use `flashvm.TaskResult`.
The result contains `done`, `status` and `value`. A successful task can
return a primitive, a live [`Ref`](AS_VARIABLE_REFS.md#as3-in-swf-9), or a
portable graph containing ordinary values and multiple live references.
`Task.cancel()` requests cooperative
cancellation.
`flashvm.Async.post(callback, ...args)` schedules work on the owner and
returns an ID for `flashvm.Async.cancel(id)`. Callbacks run during the
owner's event pump. Unloading the movie stops its workers and drops their
pending callbacks.

The worker inherits the interpreter or JIT mode and receives its own heap,
ABC domains and background collector. Arguments and captured values use the
existing graph codec. Local queues and mutexes retain their native handles.
The worker's context releases any mutex it still owns when it ends.
Pass ordinary values and explicit references together, including inside the
same arrays and objects. The worker snapshots ordinary values, retaining
cycles and aliases. Each `Ref` keeps its own live cell. A repeated reference
shares one wrapper within the transferred graph, including between an argument
and a nested property. The same rules apply to the value returned to the owner.
ByteArray receives its own buffer with the same bytes, position, endian
and object encoding. Aliases within the transferred graph refer to the
same receiving ByteArray. A `RegExp` retains its source, flags and search cursor.
A `flash.geom.Matrix` retains its six coefficients. Both objects use storage
in the receiving context.
A standalone VM uses local cells. A reference issued by the inherited StyxRPC
session uses its lease. AS3 argument count follows the shared VM and graph
budgets, including for rest parameters. To open a private StyxRPC channel in the worker,
pass its `token` to `Channel(token)` while the issuing channel is alive.
Use [`Channel.open`](AS3_CHANNEL_OPEN.md) to enroll by name.
At launch the worker snapshots the callable's application domain and its
visible parents. It also discovers plans reached by explicitly passed
instances, class tokens and bound methods, including inside nested graphs.
The worker preserves the registration order and parent links of each domain.
Independent domains can contain different classes with the same qualified name.
Copied code and state use the worker's memory budget. Ready package globals,
entered static fields, captures and arguments share one graph and its identity map.
The worker rebuilds class identities and lexical scopes in its own heap.
An authored Object or Array subclass from these plans can occur in the
graph, including a subclass with a base declared in another loaded SWF.
The receiver restores each plan's fields without running instance
constructors. When it returns a graph, the owner resolves class identities
through the exact domains retained by the task. Copies keep their own field
values. After the worker entry function returns, the worker finishes its
queued Loader operations and delivers their events before snapshotting the
result. A completion listener can fill a graph returned by the entry function.
If the graph refers to classes from a SWF loaded inside the task, the owner
restores the new definitions, scopes and class state in a separate domain
view. A task that receives such a graph from a nested task can return it
to its own owner, preserving the imported class identities and bound
receivers alongside the classes from its launch. References to definitions
available at launch keep their original identities. Native Proxy subclasses
remain isolated.
Display objects and other owner-only values remain isolated. Pass channel and
mutex capabilities explicitly. Reading an isolated slot reports
[`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) until the worker assigns its own value.
For a bound method, the worker uses a copied receiver from a supported
Object or Array subclass. The receiver is part of the argument graph, so
an explicit argument referencing the original receiver is identical to
`this` in the worker. The worker's changes to copied fields stay in its heap.
Bound methods on display objects and other owner-only receivers fail at launch.
Portable graphs can carry unmodified bound method wrappers from the copied
plans, with a portable instance or an authored Class as the receiver.
The receiving heap restores the verified
function and its receiver together, so a returned method can update the
returned copy of its instance. Repeated references to the wrapper remain aliases.

[AS3 worker implementation](../src/avm2/worker.cpp) ·
[Application plans](../src/avm2/worker_plans.cpp) ·
[Class snapshot](../src/avm2/worker_classes.cpp) ·
[Instance graph](../src/avm2/worker_array_graph.cpp) ·
[Playback and cancellation test](../tests/avm2_async.cpp) ·
[Cross-plan playback test](../tests/avm2_worker_domains.cpp) ·
[SWF loaded within a task](../tests/fixtures/avm2/demo/WorkerReturnedPlansMovie.as) ·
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
