# Array.DESCENDING

[Русский](../ru/Array.DESCENDING.md)

Request descending order from Array sorting.

## Syntax

```actionscript
Array.DESCENDING:Number = 2
```

## Result and errors

Combine with other independent flag bits when needed. For `sort`, FlashVM’s loaded profile reverses the final ordering.

## Availability

Classic Flash Player from 7 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `20,10,4`.

```actionscript
var values = [10, 4, 20];
values.sort(Array.NUMERIC + Array.DESCENDING);
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SORT_ORDER.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#DESCENDING)
