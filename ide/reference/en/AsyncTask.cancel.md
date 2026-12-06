# AsyncTask.cancel

[Русский](../ru/AsyncTask.cancel.md)

Ask a detached task to stop at a runtime checkpoint.

## Syntax

```actionscript
task.cancel():Void
```

## Result and errors

Returns `undefined` after recording the request. Repeated cancellation is safe and a task that already finished keeps its result. A worker that observes cancellation completes with an error. For supported paired requests the runtime attempts Styx flush and fid cleanup. A provider can already have applied part of an operation.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

The owner receives the final status when the task finishes. A normal completion may win the race with cancellation.

```actionscript
var task = asinc {
    var pause = thread.sleepMs(1000);
    return 42;
};
task.cancel();
task.onDone(function(result) {
    trace(result.status);
});
```

[AsyncTask.poll](AsyncTask.poll.md) · [Async.cancel](Async.cancel.md) · [Provider guide](../../../flashVM/doc/ASINC_CANCEL.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
