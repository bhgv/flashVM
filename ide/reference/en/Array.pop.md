# Array.pop

[Русский](../ru/Array.pop.md)

Remove and return the last element of an ordinary array.

## Syntax

```actionscript
values.pop():Object
```

## Result and errors

Returns the removed value, or `undefined` for an empty array. An element can itself be undefined. The remaining indices keep their positions. The logical length decreases by one when an element position is removed.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `42` and then `20`.

```actionscript
var values = [20, 42];
var removed = values.pop();
trace(removed);
trace(values[0]);
```

[Array.length](Array.length.md) · [Array.push](Array.push.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_REMOVE.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#pop%28%29)
