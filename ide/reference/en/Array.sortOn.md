# Array.sortOn

[Русский](../ru/Array.sortOn.md)

Order array elements by one or more named fields.

## Syntax

```actionscript
values.sortOn(fieldName:Object[, options:Object]):Object
```

## Parameters

- `fieldName` — A field name String or an Array of names in comparison priority order.
- `options` — One numeric flag mask or an Array of masks corresponding to the field names. See [Array.sort](Array.sort.md) for individual flags. Use one field and one numeric mask for a single key.

## Result and errors

Normally reorders and returns the receiver. It compares further fields when an earlier key ties. The indexed and unique options can return an index Array or zero instead. In the loaded FlashVM profile sortOn reads stored fields during comparison. The execution budget applies to field selection and sorting.

## Availability

Classic Flash Player from 6 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

The smallest numeric score is first, so this prints `4`.

```actionscript
var left = [];
left.score = 12;
var right = [];
right.score = 4;
var rows = [left, right];
rows.sortOn("score", Array.NUMERIC);
var first = rows[0];
trace(first.score);
```

[Array.sort](Array.sort.md) · [Array.NUMERIC](Array.NUMERIC.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SORT_ON_ARGUMENTS.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#sortOn%28%29)
