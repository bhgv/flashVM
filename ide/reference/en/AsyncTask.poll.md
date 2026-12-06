# AsyncTask.poll

[Русский](../ru/AsyncTask.poll.md)

Read a detached task’s completion state without waiting.

## Syntax

```actionscript
task.poll():Object
```

## Result and errors

Returns a new object with `done:Boolean`, `status:Number` and `value`. Before completion it has `done=false`, status `FVM_NOT_FOUND` and `value=undefined`. After completion it has `done=true`, the final status and the copied primitive result on success. Use [onDone](AsyncTask.onDone.md) when a callback is more suitable than polling.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

`done` can already be true if the worker has finished. Inspect `status` before using `value`.

```actionscript
var task = asinc { return 42; };
var result = task.poll();
trace(result.done);
```

[AsyncTask](AsyncTask.md) · [Provider guide](../../../flashVM/doc/ASINC_POLL.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
