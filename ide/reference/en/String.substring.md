# String.substring

[Русский](../ru/String.substring.md)

Copy the text between two bounded absolute UTF-16 positions.

## Syntax

```actionscript
text.substring(start:Number[, end:Number]):String
```

## Parameters

- `start` — First endpoint. A negative value is bounded to zero.
- `end` — Second endpoint, limited to string length. Omission uses the end of the string.

## Result and errors

Returns the units starting at the smaller resolved endpoint and ending before the larger. If the endpoints are reversed, they are swapped. Use [slice](String.slice.md) for negative positions relative to the end or an empty result from a reversed range.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `ren` after exchanging the two endpoints.

```actionscript
var text = "render";
trace(text.substring(3, 0));
```

[String.slice](String.slice.md) · [String.substr](String.substr.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_INDICES.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#substring%28%29)
