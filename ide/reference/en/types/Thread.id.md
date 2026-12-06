# Thread.id

[Русский](../../ru/types/Thread.id.md)

Read the context ID reserved for the worker when the handle is created.

## Syntax

```actionscript
job.id:Number
```

## Result and errors

Read-only integer. It is available before [start](Thread.start.md) and equals the [thread.id()](../thread.id.md) value inside that worker. It remains meaningful within the current process.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Thread](Thread.md) · [Thread.state](Thread.state.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
