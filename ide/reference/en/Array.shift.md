# Array.shift

[Русский](../ru/Array.shift.md)

Remove and return the first element of an ordinary array.

## Syntax

```actionscript
values.shift():Object
```

## Result and errors

Returns the removed value, or `undefined` for an empty array. An element can itself be undefined. Following elements move one position toward the beginning. The logical length decreases by one when an element position is removed.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `20` and then `42`.

```actionscript
var values = [20, 42];
var removed = values.shift();
trace(removed);
trace(values[0]);
```

[Array.length](Array.length.md) · [Array.unshift](Array.unshift.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_REMOVE.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#shift%28%29)
