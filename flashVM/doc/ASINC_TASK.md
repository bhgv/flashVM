# Detached AS1 and AS2 tasks on OS threads

[Русский](ASINC_TASK.ru.md) · [Compiler profiles](../../compiler/ASINC.md) ·
[Owner-loop posts](ASYNC.md) · [C worker API](WORKER_FUNCTION.md)

Compile with `as1_viewc` or `as2_viewc`, FIR and SWL. A named or anonymous `asinc function`
starts a worker on each invocation. A block starts when execution reaches it,
even when the task handle is discarded.

`foo(...)` calls a regular function inline. `asinc foo(...)` resolves the
same function, evaluates its arguments on the caller and runs the body
in a new OS thread. The caller continues and the worker's result is discarded.

```actionscript
var total = 40;
var task = asinc {
    total = total + 2;
    return total;
};
```

Each worker owns a FlashVM context on an OS thread. Up to eight positional
arguments are copied as one graph. Script tasks inherit the launching movie's
AVM1 version rules and execution mode before restoring that graph. The owner
retains the timeline, assets and movie bytes. The compiler retains lexical
activations and resolves free bindings from the definition's scope at launch. The
paired player provides [ordinary mounted VFS](ASINC_VFS.md).

An ordinary function expression with no free bindings can travel as an argument
to a detached task. It runs with the worker's built-ins and can construct its own
local closures there.

## Publication and notification

The owner accepts worker changes before advancing a frame and publishes
its own changes afterwards. [`fvm_timers_poll`](../include/flashvm/timers.h#L22) supplies the equivalent owner
boundary for an embedder without frame advancement. Workers check for input at
their VM checkpoints. A simultaneous divergent update to one captured binding
fails the task with [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Successful publications preserve direct
aliases between captured roots and aliases within each serialized value.

`total.onChangeVarAsinc(callback)` registers a callback for the lexical binding.
It receives `(previous, current, name, writer, version)` from the subscriber's
queue after the accepted publication. The writer is the task's ID in the
launching context, or zero for the launching owner. The version counts accepted
publications of that binding in the task exchange. Pass `null` to remove the
subscription. Object arguments are detached copies. The current profile uses
serialized per-binding snapshots. Shared copy-on-write storage, nested
cross-binding graph identity, live `ref` and a live MovieClip receiver remain
outside the profile.

## Task operations

| Operation | Result |
| --- | --- |
| [`Async.run(function[, ...args])`](ASINC_RUN.md) | Copy a serializable AVM1 closure and start its body on a worker. |
| [`Async.wait()`](ASINC_WAIT.md) | Block a capturing worker until an owner publication or cancellation. |
| [`task.poll()`](ASINC_POLL.md) | Read completion, status and the copied primitive result without waiting. |
| [`task.onDone(callback)`](ASINC_ON_DONE.md) | Queue a completion callback on the launching context. |
| [`task.cancel()`](ASINC_CANCEL.md) | Request cooperative cancellation at a VM checkpoint. |

The owner can run up to 32 tasks at once. The owner keeps a reached block
or prefixed call alive until completion even if the program drops its result.
Collecting a handle from a detached function call requests cancellation. At the next owner
boundary after a task finishes, the owner releases the native thread handle
and its synchronization resources. The script handle keeps its primitive
result available for repeated polls and late completion callbacks. Context
teardown requests stops and joins the workers still running. The paired
player installs `Async` and services its timer queue. C embedders enable it with
[`fvm_async_install`](../include/flashvm/async.h#L15).

The [IDE task selector](../../ide/DEBUGGER.md#debug-asinc-tasks) can pause a
paired player's AS worker and inspect its frames and locals.

The [paired player test](../../ide/tests/check_flash_peers.py) compiles a real
[lexical capture fixture](../tests/styxrpc/peer-asinc-captures.as),
verifies publication in both directions and checks the callback and array alias
in the owner. Run with `--asinc-only`, the player, FIR and SWL paths, and
`--as1 /path/to/as1_viewc` or `--as2 /path/to/as2_viewc`. Both runs verify
the source language in the generated FIR and exercise the interpreter and JIT.
Pass `--tcp` for a TCP connection.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_async_install` | function | [include/flashvm/async.h:15](../include/flashvm/async.h#L15) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_timers_poll` | function | [include/flashvm/timers.h:22](../include/flashvm/timers.h#L22) |
<!-- source-links:end -->
