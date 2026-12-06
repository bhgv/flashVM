# gc.mode

[Русский](../ru/gc.mode.md)

Change the collection threshold of the current context, suspend automatic work or request one full collection.

## Syntax

```actionscript
gc.mode(mode:Number):Void
```

## Parameters

- `mode` — An integer from `-100` to `100` gives a threshold of `1000 - 9 * mode` allocations. `101` suspends automatic collection. `102` requests one full pass and preserves the stored policy.

## Result and errors

Returns `undefined`. Invalid modes fail before changing the policy. A full pass has the same finalization and reentry rules as [gc.collect](gc.collect.md). Restore the old mode after a temporary change.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Prints `101` and then restores the previous policy.

```actionscript
var saved = gc.state();
gc.mode(101);
trace(gc.state());
gc.mode(saved);
```

[gc.state](gc.state.md) · [gc.step](gc.step.md) · [Provider guide](../../../flashVM/doc/ACTIONSCRIPT_EXTENSIONS.md) · [Implementation](../../../flashVM/src/gc/mark_sweep/api.cpp)
