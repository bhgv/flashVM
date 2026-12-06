# thread.join

[Русский](../ru/thread.join.md)

Wait for one or more distinct named-function workers and retrieve their results.

## Syntax

```actionscript
thread.join(first:Thread[, ...others]):Object
```

## Parameters

- `first` — One live [Thread](types/Thread.md) handle belonging to the caller.
- `...others` — Additional distinct handles. All handles are checked before the first join.

## Result and errors

With one argument returns that worker’s result. With several, returns an indexed object in argument order, starting at index zero. Joining starts any suspended worker. A failed worker’s error is propagated after the remaining workers are joined. Self-join and repeated handles in one call are invalid.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Run in a local FlashVM host. Prints `42` after both workers finish.

```actionscript
function twice(value) {
    return value * 2;
}
var first = thread.run("twice", 10);
var second = thread.run("twice", 11);
var results = thread.join(first, second);
trace(results[0] + results[1]);
```

[Thread.join](types/Thread.join.md) · [thread.run](thread.run.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
