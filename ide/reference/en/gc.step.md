# gc.step

[Русский](../ru/gc.step.md)

Ask the current context to run its threshold-based collection check.

## Syntax

```actionscript
gc.step():Number
```

## Result and errors

Returns the number of objects reclaimed, or zero when no pass is due. Its threshold depends on [gc.mode](gc.mode.md). The scheduled check can leave the heap intact while collection is suspended. Use [gc.collect](gc.collect.md) when you need an explicit pass.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

A successful check prints `true` whether or not a pass was due.

```actionscript
var released = gc.step();
trace(!Math.max(0, 0 - released));
```

[gc.collect](gc.collect.md) · [gc.state](gc.state.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/gc/mark_sweep/api.cpp)
