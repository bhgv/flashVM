# mutex.new

[Русский](../ru/mutex.new.md)

Create an unlocked mutex owned by the current FlashVM context.

## Syntax

```actionscript
mutex.new():Mutex
```

## Result and errors

Returns the local [Mutex](types/Mutex.md) wrapper. It can be passed as a capability in an in-process channel. A destination context gets its own wrapper for the same native lock. The lifetime of the lock extends through its holders and queued references.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

A newly created mutex has state `0`.

```actionscript
var guard = mutex.new();
trace(guard.state);
guard.close();
```

[Mutex.set](types/Mutex.set.md) · [mutex.list](mutex.list.md) · [Provider guide](../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
