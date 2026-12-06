# Async.observe

[Русский](../ru/Async.observe.md)

Subscribe to accepted `asinc` publications for a variable in the current lexical scope.

## Syntax

```actionscript
Async.observe(name:String, callback:Function):Void
Async.observe(name:String, null):Void
```

## Parameters

- `name` — Exact name of an existing lexical binding. The runtime resolves its owner at registration.
- `callback` — A function receiving `(previous, current, name, writer, version)` after publication. `writer` is the task ID, or zero for the owner. Pass `null` to unsubscribe.

## Result and errors

Returns `undefined`. A second subscription replaces the first. The owner invokes the callback from its scheduler with detached copies of object values. An unknown binding or invalid callback fails at registration. `counter.onChangeVarAsinc(callback)` is the source-language form for the same operation.

## Availability

FlashVM extension for AS1/AS2. The paired player installs `Async`. An embedding host enables it with `fvm_async_install` and runs the owner’s timer poll.

## Example

Service the owner poll until it accepts the worker’s update. The callback then prints `42`.

```actionscript
var counter = 0;
Async.observe("counter", function(before, current) {
    trace(current);
});
var job = asinc {
    counter = 42;
    return counter;
};
```

[Async.wait](Async.wait.md) · [AsyncTask.onDone](AsyncTask.onDone.md) · [Provider guide](../../../flashVM/doc/ASINC_TASK.md) · [Implementation](../../../flashVM/src/standard/async_observers.cpp)
