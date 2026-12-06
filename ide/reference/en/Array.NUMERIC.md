# Array.NUMERIC

[Русский](../ru/Array.NUMERIC.md)

Select numeric ordering for numeric keys.

## Syntax

```actionscript
Array.NUMERIC:Number = 16
```

## Result and errors

Use this option with Number data or Number field values. FlashVM compares two Numbers directly in this mode. Values of other types follow the AVM1 comparison rules.

## Availability

Classic Flash Player from 7 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `4,12,30`.

```actionscript
var values = [12, 4, 30];
values.sort(Array.NUMERIC);
trace(values.join());
```

[Array.sort](Array.sort.md) · [Array.sortOn](Array.sortOn.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SORT_COERCION.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#NUMERIC)
