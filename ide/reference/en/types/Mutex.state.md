# Mutex.state

[Русский](../../ru/types/Mutex.state.md)

Read the ownership snapshot of a mutex.

## Syntax

```actionscript
guard.state:Number
```

## Result and errors

This read-only property is `1` when owned and `0` when free. It has the same observation and closed-resource behavior as [touch](Mutex.touch.md).

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Mutex.origin](Mutex.origin.md) · [Mutex.touch](Mutex.touch.md) · [Provider guide](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
