# Array.slice

[Русский](../ru/Array.slice.md)

Copy a half-open range of array positions to a new Array.

## Syntax

```actionscript
values.slice([startIndex:Number = 0[, endIndex:Number]]):Array
```

## Parameters

- `startIndex` — First position included, from zero. A negative index counts back from the length. The default is zero.
- `endIndex` — First position excluded. The default is array length. A negative value counts back from the end.

## Result and errors

Returns a shallow copy. An end at or before the resolved start produces an empty Array for ordinary ranges. This leaves the source array’s entries intact. Objects remain shared. Loaded AVM1 uses signed index conversion, with historical edge cases documented in the implementation guide.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `20,30` and then `4`.

```actionscript
var values = [10, 20, 30, 40];
var middle = values.slice(1, 3);
trace(middle.join());
trace(values.length);
```

[Array.splice](Array.splice.md) · [Array.concat](Array.concat.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_SLICE.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#slice%28%29)
