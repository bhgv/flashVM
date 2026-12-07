# Mutex.close

[Русский](../../ru/types/Mutex.close.md)

Retire a mutex after its participants have finished using it.

## Syntax

```actionscript
guard.close():Void
```

## Result and errors

Returns `undefined`. Closing a local lock marks the shared resource closed and discards current ownership. Existing wrappers observe the closure. It is safe to repeat after successful close. Close after finishing protected work. Release with [reset](Mutex.reset.md) if other participants still need the lock.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Both closes of this local mutex succeed.

```actionscript
var guard = new Mutex();
guard.close();
guard.close();
```

[Mutex.reset](Mutex.reset.md) · [Mutex](Mutex.md) · [Provider guide](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
