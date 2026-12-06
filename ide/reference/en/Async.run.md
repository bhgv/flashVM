# Async.run

[Русский](../ru/Async.run.md)

Start one serializable AVM1 function on a dedicated OS thread. Its private context can run while the movie keeps handling input.

## Syntax

```actionscript
Async.run(fn:Function[, ...args]):AsyncTask
```

## Parameters

- `fn` — An AVM1 function from the caller. The graph describing the function and its captures must support detached copying.
- `...args` — Up to eight values, copied together. The copy preserves supported aliases and cycles.

## Result and errors

Returns an [AsyncTask](AsyncTask.md) after launching the worker. Unsupported native functions or captures, allocation errors and the per-context task limit can prevent launch. Completion returns a primitive value. Returning an object fails completion. The worker has no movie timeline.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

Keep `task` reachable. The completion callback prints `42` after the owner processes the result.

```actionscript
var task = Async.run(function(value) {
    return value * 2;
}, 21);
task.onDone(function(result) {
    if (!result.status) {
        trace(result.value);
    }
});
```

[Async.post](Async.post.md) · [AsyncTask.onDone](AsyncTask.onDone.md) · [Provider guide](../../../flashVM/doc/ASINC_RUN.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
