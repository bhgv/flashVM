# Async.wrap

[Русский](../ru/Async.wrap.md)

Create a function which launches a detached worker whenever it is called. The `asinc function` syntax uses this operation.

## Syntax

```actionscript
Async.wrap(fn:Function[, captures:String]):Function
```

## Parameters

- `fn` — An AVM1 script function with up to eight formal parameters.
- `captures` — Capture specification supplied by the compiler for `asinc function`. Omit this argument for a function with no lexical captures.

## Result and errors

Returns a function, with no worker started yet. Calling the wrapper launches the task and returns its [AsyncTask](AsyncTask.md). Call with the declared parameter count. Invalid or unsupported function bodies fail when preparing the wrapper.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

The worker begins at `twice(21)`. The owner callback prints `42`.

```actionscript
var twice = Async.wrap(function(value) {
    return value * 2;
});
var task = twice(21);
task.onDone(function(result) {
    trace(result.value);
});
```

[Async.run](Async.run.md) · [Async.block](Async.block.md) · [Provider guide](../../../flashVM/doc/ASINC_TASK.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
