# Mutex.set

[Русский](../../ru/types/Mutex.set.md)

Acquire the mutex for this executing VM context.

## Syntax

```actionscript
guard.set():Boolean
```

## Result and errors

Returns `true` after acquisition. A local lock held elsewhere waits cooperatively. Reacquiring in the same context, using a closed lock or cancelling the wait reports an error. Hold ownership only for the critical section, then call [reset](Mutex.reset.md).

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The local uncontended acquire prints `true`.

```actionscript
var guard = mutex.new();
trace(guard.set());
guard.reset();
guard.close();
```

[Mutex.reset](Mutex.reset.md) · [Mutex.touch](Mutex.touch.md) · [Provider guide](../../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
