# Array.UNIQUESORT

[Русский](../ru/Array.UNIQUESORT.md)

Reject a sort if two items compare as equal.

## Syntax

```actionscript
Array.UNIQUESORT:Number = 4
```

## Result and errors

The call returns numeric zero if it finds a duplicate key. FlashVM leaves the original ordering in place in this case. Any side effects of a custom comparator can already have occurred.

## Availability

Classic Flash Player from 7 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `0` and `9,2,2`.

```actionscript
var values = [9, 2, 2];
trace(values.sort(Array.NUMERIC + Array.UNIQUESORT));
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SORT_COERCION.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#UNIQUESORT)
