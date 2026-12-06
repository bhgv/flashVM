# Thread.state

[Русский](../../ru/types/Thread.state.md)

Read a snapshot of a named-function worker’s lifecycle without waiting for it.

## Syntax

```actionscript
job.state():Number
```

## Result and errors

Returns `0` for suspended, `1` for running, `2` for finished or `3` for joined. The state can change after the call. A finished state alone gives no information about success. Obtain the result or error through [join](Thread.join.md).

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Thread.ret](Thread.ret.md) · [Thread.start](Thread.start.md) · [Provider guide](../../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
