# Array

[Русский](../ru/Array.md)

Store an ordered collection of values by zero-based index. An Array can contain gaps and mix strings, numbers, arrays and other values.

## Syntax

```actionscript
new Array()
new Array(length:Number)
new Array(first:Object, second:Object[, ...values])
```

## Parameters

- `length` — A single numeric argument sets the initial logical length. An Array literal such as `[42]` creates one element with the numeric value `42`.
- `first, second, ...values` — Values stored at consecutive indices. A single nonnumeric value is also accepted as an element.

## Result and errors

The constructor creates a new Array. Use [length](Array.length.md) for its logical extent, [concat](Array.concat.md) or [slice](Array.slice.md) for a shallow copy, [splice](Array.splice.md) for edits and [sort](Array.sort.md) for ordering. Nested objects can be shared by multiple arrays.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

The array holds three strings in insertion order. Trace shows the three stages joined with arrows.

```actionscript
var queue = ["build", "test"];
queue.push("run");
trace(queue.join(" → "));
```

[Array.push](Array.push.md) · [Array.join](Array.join.md) · [Array.length](Array.length.md) · [Array.sortOn](Array.sortOn.md) · [Provider guide](../../../flashVM/doc/ARRAY_LEGACY_PROTOTYPE.md) · [Implementation](../../../flashVM/src/standard/base.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/Array.html)
