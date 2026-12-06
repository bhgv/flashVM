# gc.count

[Русский](../ru/gc.count.md)

Read the number of objects currently owned by this VM context.

## Syntax

```actionscript
gc.count():Number
```

## Result and errors

Returns a nonnegative integer without triggering a collection. It includes objects that are still allocated and could be freed next time. Use [gc.collect](gc.collect.md) to count objects released in a pass.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The count includes the movie context’s installed objects.

```actionscript
trace(gc.count());
```

[gc.collect](gc.collect.md) · [gc.state](gc.state.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/gc/mark_sweep/api.cpp)
