# Thread.start

[Русский](../../ru/types/Thread.start.md)

Release a suspended named-function worker so it can execute.

## Syntax

```actionscript
job.start():Void
```

## Result and errors

Returns `undefined` after requesting start and does not wait for the function. Repeating start is harmless. [Join](Thread.join.md) also starts a suspended handle.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Run in a local FlashVM host. The owner prints `42` after joining.

```actionscript
function identity(value) {
    return value;
}
var job = thread.runSuspended("identity", 42);
job.start();
trace(job.join());
```

[Thread.state](Thread.state.md) · [thread.runSuspended](../thread.runSuspended.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
