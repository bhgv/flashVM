# thread.run

[Русский](../ru/thread.run.md)

Start a registered named ActionScript function on a separate OS thread with its own VM context.

## Syntax

```actionscript
thread.run(functionName:String, [input:Object], [sharedChannel:Channel]):Thread
```

## Parameters

- `functionName` — Exact name of a registered ActionScript function.
- `input` — Optional serializable value passed to the function. Omission passes `undefined`. The worker receives a graph snapshot that preserves supported aliases and cycles.
- `sharedChannel` — An optional native [Channel](types/Channel.md) published in the worker as `sharedChannel`. Omit this argument for no sharing.

## Result and errors

Returns an active [Thread](types/Thread.md). The worker has its own heap and receives copies of named function definitions. Invalid arguments, a missing function, a failed snapshot or an exclusive filesystem mount prevent launch. Use [join](types/Thread.join.md) to retrieve the result and observe execution errors.

## Availability

FlashVM extension for a local context with `fvm_extensions_install` and without an exclusive root mount. For the paired movie with its mounted VFS use [Async.run](Async.run.md) or `asinc`.

## Example

In a local player, the owner prints `42` after the worker finishes.

```actionscript
function twice(value) {
    return value * 2;
}
var work = thread.run("twice", 21);
trace(work.join());
```

[Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md)
