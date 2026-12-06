# thread.id

[Русский](../ru/thread.id.md)

Read the identity of the executing FlashVM context.

## Syntax

```actionscript
thread.id():Number
```

## Result and errors

Returns an exactly representable process-local integer in `1..4294967295`. Different contexts have their own IDs. Compare with [Thread.id](types/Thread.id.md) to associate a worker’s messages with its handle.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

`true` identifies an active movie context as well as a worker context.

```actionscript
trace(!!thread.id());
```

[Thread.id](types/Thread.id.md) · [thread.stopRequested](thread.stopRequested.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
