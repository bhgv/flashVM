# gc.state

[Русский](../ru/gc.state.md)

Read the stored collection policy for the current context.

## Syntax

```actionscript
gc.state():Number
```

## Result and errors

Returns an integer from `-100` to `100`, or `101` while automatic collection is suspended. The one-shot `gc.mode(102)` leaves this value unchanged.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Prints `true` after a full pass with the saved policy still in effect.

```actionscript
var previous = gc.state();
gc.mode(102);
trace(!(gc.state() - previous));
```

[gc.mode](gc.mode.md) · [gc.collect](gc.collect.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/gc/mark_sweep/api.cpp)
