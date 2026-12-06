# mutex.list

[Русский](../ru/mutex.list.md)

List mutex wrappers that currently exist in this context.

## Syntax

```actionscript
mutex.list():Object
```

## Result and errors

Returns an indexed object with `length`. It can include unreachable wrappers awaiting collection. Retaining the result keeps its listed objects reachable. The listing is local to this context.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The new mutex is present, so the count is positive.

```actionscript
var guard = mutex.new();
var locks = mutex.list();
trace(!!locks.length);
guard.close();
```

[mutex.new](mutex.new.md) · [Mutex.origin](types/Mutex.origin.md) · [Provider guide](../../../flashVM/doc/MUTEX_CHANNEL_DEBUG.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
