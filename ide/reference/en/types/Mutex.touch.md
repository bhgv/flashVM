# Mutex.touch

[Русский](../../ru/types/Mutex.touch.md)

Read whether the mutex is currently owned.

## Syntax

```actionscript
guard.touch():Boolean
```

## Result and errors

Returns `true` if a context holds the lock and `false` if it is free. The local query does not acquire it. State may change immediately. A closed lock reports an error.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

A free lock returns `false`.

```actionscript
var guard = new Mutex();
trace(guard.touch());
guard.close();
```

[Mutex.state](Mutex.state.md) · [Mutex.set](Mutex.set.md) · [Provider guide](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
