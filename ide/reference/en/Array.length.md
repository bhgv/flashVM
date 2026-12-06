# Array.length

[Русский](../ru/Array.length.md)

Read or set the logical extent of an Array.

## Syntax

```actionscript
values.length:Number
```

## Result and errors

For ordinary arrays, indexed writes past the current end extend the length to the new index plus one. Explicitly reducing the length drops ordinary elements beyond the new end. Holes count toward the logical length. Legacy loaded SWFs have dedicated rules for custom and protected length/index properties, described in the implementation guide.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `2` and then `undefined` for the removed element.

```actionscript
var values = [10, 20, 42];
values.length = 2;
trace(values.length);
trace(values[2]);
```

[Array](Array.md) · [Array.push](Array.push.md) · [Array.splice](Array.splice.md) · [Provider guide](../../../flashVM/doc/ARRAY_INDEX_LIVE_LENGTH.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#length)
