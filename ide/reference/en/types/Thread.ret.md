# Thread.ret

[Русский](../../ru/types/Thread.ret.md)

Read the worker’s result without joining it.

## Syntax

```actionscript
job.ret():Object
```

## Result and errors

Returns `undefined` if the worker has yet to finish or actually returned that value. Inspect [state](Thread.state.md) to distinguish the cases. A completed failure propagates the worker error. Repeated reads of a decoded object return the same object in the caller’s context.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Thread.join](Thread.join.md) · [thread.run](../thread.run.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
