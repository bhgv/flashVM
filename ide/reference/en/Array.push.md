# Array.push

[Русский](../ru/Array.push.md)

Append one or more items to an array, preserving their argument order.

## Syntax

```actionscript
values.push([first:Object[, ...values]]):Number
```

## Parameters

- `first, ...values` — Values stored in argument order. A value that is itself an array occupies one position.

## Result and errors

Returns the resulting length. A call without arguments returns the current length. A protected or oversized receiver can fail or retain protected slots under the loaded-SWF rules.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

The order is `20,22,1,2` and the length is `4`.

```actionscript
var values = [20, 22];
var size = values.push(1, 2);
trace(values.join());
trace(size);
```

[Array.length](Array.length.md) · [Array.pop](Array.pop.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_PUSH.md) · [Implementation](../../../flashVM/src/standard/array_generic.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html#push%28%29)
