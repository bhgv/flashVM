# Mutex.reset

[Русский](../../ru/types/Mutex.reset.md)

Release the lock from the context that acquired it.

## Syntax

```actionscript
guard.reset():Boolean
```

## Result and errors

Returns `true` when it releases ownership. A waiting context can then acquire it. Releasing another context’s lock, an unlocked mutex or a closed resource reports an error.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The owner of the mutex prints `true` when releasing it.

```actionscript
var guard = mutex.new();
guard.set();
trace(guard.reset());
guard.close();
```

[Mutex.set](Mutex.set.md) · [Mutex.close](Mutex.close.md) · [Provider guide](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
