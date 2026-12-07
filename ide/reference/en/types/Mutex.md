# Mutex

[Русский](../../ru/types/Mutex.md)

A native lock wrapper returned by `new Mutex()` or received as a capability. Inspect its [state](Mutex.state.md) and [origin](Mutex.origin.md) from the current context.

## Syntax

```actionscript
var guard = new Mutex();
```

## Result and errors

Acquire with [set](Mutex.set.md), release ownership with [reset](Mutex.reset.md) and retire the shared resource with [close](Mutex.close.md). Locks are nonrecursive. An owner that finishes the critical section must release it even when other wrappers refer to the same lock.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Mutex.touch](Mutex.touch.md) · [thread.id](../thread.id.md) · [Provider guide](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
