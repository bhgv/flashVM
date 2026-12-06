# Array.splice

[Русский](../ru/Array.splice.md)

Remove a range and optionally put replacement values at its start.

## Syntax

```actionscript
values.splice(startIndex:Number[, deleteCount:Number[, ...insert]]):Array
```

## Parameters

- `startIndex` — First affected position, zero-based. A negative value normally counts back from the end.
- `deleteCount` — Number of positions to remove. Zero inserts without removal. Omission removes the remaining suffix in the loaded SWF profile.
- `...insert` — Optional replacement values in argument order.

## Result and errors

Returns the Array of removed values and updates the receiver. A protected receiver or resource limit can change which mutations succeed. After a later error prior writes can remain visible. Use [slice](Array.slice.md) to copy with no mutation.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `20` and then `10,42,30`.

```actionscript
var values = [10, 20, 30];
var removed = values.splice(1, 1, 42);
trace(removed.join());
trace(values.join());
```

[Array.slice](Array.slice.md) · [Array.length](Array.length.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SPLICE_MUTATION.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#splice%28%29)
