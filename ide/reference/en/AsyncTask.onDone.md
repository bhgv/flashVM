# AsyncTask.onDone

[Русский](../ru/AsyncTask.onDone.md)

Register one notification for completion of a detached task.

## Syntax

```actionscript
task.onDone(callback:Function):Void
task.onDone(null):Void
```

## Parameters

- `callback` — A same-context function receiving the [poll](AsyncTask.poll.md) result with `done=true`. A new registration replaces the previous one. Pass `null` to remove a registration before it is queued.

## Result and errors

Returns `undefined`. The owner queues the callback after applying accepted capture publications. Failed and cancelled tasks also report their final status. Late registration on a completed task queues another delivery. Keep the task alive until its callback is queued.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

The owner prints `42` while it continues polling its scheduler.

```actionscript
var task = asinc { return 42; };
task.onDone(function(result) {
    if (!result.status) {
        trace(result.value);
    }
});
```

[AsyncTask](AsyncTask.md) · [AsyncTask.cancel](AsyncTask.cancel.md) · [Provider guide](../../../flashVM/doc/ASINC_ON_DONE.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
