# Async.cancel

[Русский](../ru/Async.cancel.md)

Remove one pending callback from the same context’s scheduler.

## Syntax

```actionscript
Async.cancel(id:Number):Void
```

## Parameters

- `id` — The numeric ID returned by [Async.post](Async.post.md). Posted calls and timers share the scheduler’s ID space.

## Result and errors

Returns `undefined`. A missing or already dispatched ID has no effect. A running callback continues. Use [AsyncTask.cancel](AsyncTask.cancel.md) for a task running on a worker.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

Cancel on the same turn to suppress the `pending` trace.

```actionscript
var id = Async.post(function() {
    trace("pending");
});
Async.cancel(id);
```

[Provider guide](../../../flashVM/doc/ASYNC.md) · [Implementation](../../../flashVM/src/standard/timers.cpp)
