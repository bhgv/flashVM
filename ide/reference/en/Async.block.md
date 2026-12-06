# Async.block

[Русский](../ru/Async.block.md)

Launch a zero-argument task as soon as the call is reached. The `asinc { ... }` syntax uses this operation.

## Syntax

```actionscript
Async.block(fn:Function[, captures:String]):AsyncTask
```

## Parameters

- `fn` — An AVM1 function to execute in the detached context.
- `captures` — Capture specification supplied by the compiler for an `asinc` block. Omit it for a function with no lexical captures.

## Result and errors

Returns an [AsyncTask](AsyncTask.md). A reached block can continue if the caller discards the result. Argument or thread-creation errors prevent launch. Check eventual completion on the returned handle.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

The owner callback prints `42` once the block completes.

```actionscript
var task = Async.block(function() {
    return 42;
});
task.onDone(function(result) {
    trace(result.value);
});
```

[Async.wrap](Async.wrap.md) · [AsyncTask.poll](AsyncTask.poll.md) · [Provider guide](../../../flashVM/doc/ASINC_TASK.md) · [Implementation](../../../flashVM/src/standard/async_tasks.cpp)
