# gc.collect

[Русский](../ru/gc.collect.md)

Run a full collection of unreachable objects on the owning VM thread.

## Syntax

```actionscript
gc.collect():Number
```

## Result and errors

Returns the number of objects reclaimed by the pass. It can run finalizers and pause the current movie while traversing the heap. The collector rejects reentry during finalization. A finalizer’s error can propagate after the remaining sweep work finishes.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Inspect the reclaimed count. Other unreachable objects may be collected in the same pass.

```actionscript
var sample = [42];
sample = null;
var reclaimed = gc.collect();
trace(reclaimed);
```

[gc.step](gc.step.md) · [gc.count](gc.count.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/gc/mark_sweep/api.cpp)
