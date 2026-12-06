# String.slice

[Русский](../ru/String.slice.md)

Copy a half-open range of UTF-16 units without altering the input.

## Syntax

```actionscript
text.slice(start:Number[, end:Number]):String
```

## Parameters

- `start` — First included position. A negative value counts from the end.
- `end` — First excluded position. Negative values count from the end. Omission uses the String length.

## Result and errors

Returns the text within the bounded range. An end at or before the resolved start gives an empty string. Indices must be on scalar boundaries to preserve a complete supplementary character in the slice.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `der` by starting three units before the end.

```actionscript
var text = "render";
trace(text.slice(0 - 3));
```

[String.substring](String.substring.md) · [String.substr](String.substr.md) · [String.scalarOffset](String.scalarOffset.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#slice%28%29)
