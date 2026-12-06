# Array.RETURNINDEXEDARRAY

[Русский](../ru/Array.RETURNINDEXEDARRAY.md)

Return the source indices of the sorted order.

## Syntax

```actionscript
Array.RETURNINDEXEDARRAY:Number = 8
```

## Result and errors

The result is a new Array of zero-based indices. Each result element refers to a position in the original Array, whose order is preserved.

## Availability

Classic Flash Player from 7 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints the ordered indices `1,2,0` and then the original values.

```actionscript
var values = [30, 10, 20];
var order = values.sort(Array.NUMERIC + Array.RETURNINDEXEDARRAY);
trace(order.join());
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SORT_COPYBACK.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#RETURNINDEXEDARRAY)
