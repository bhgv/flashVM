# Array.concat

[Русский](../ru/Array.concat.md)

Make a new Array by appending values or the elements of other arrays to the receiver’s sequence.

## Syntax

```actionscript
values.concat([first:Object[, ...values]]):Array
```

## Parameters

- `first, ...values` — Any supplied Array contributes its elements one level deep. Other values each contribute one element. With no arguments this copies the receiver.

## Result and errors

Returns the new Array. The source arrays retain their order and lengths. Objects in the result are the same objects as in the inputs. The VM bounds traversal and can report an allocation or execution-limit error.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `x y z` and then `1`.

```actionscript
var first = ["x"];
var second = ["y", "z"];
var copy = first.concat(second);
trace(copy.join(" "));
trace(first.length);
```

[Array.slice](Array.slice.md) · [Array.push](Array.push.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_CONCAT.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#concat%28%29)
