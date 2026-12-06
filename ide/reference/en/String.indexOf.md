# String.indexOf

[Русский](../ru/String.indexOf.md)

Find the first occurrence of a substring within the selected search range.

## Syntax

```actionscript
text.indexOf(value:String[, startIndex:Number]):Number
```

## Parameters

- `value` — Substring to find, compared using its exact UTF-16 units.
- `startIndex` — Optional starting position in UTF-16 units. Omission searches from the beginning of the string. The starting position is included. A start past the length fails even for an empty needle in loaded SWFs.

## Result and errors

Returns the zero-based match index or `-1` if there is no match. A loaded FlashVM call with no value argument returns `undefined`. Matching is case-sensitive.

## Availability

Classic Flash Player from 5 in the AS2 reference range through Player 8. Available in FlashVM’s AVM1 library with DisVM optional.

## Example

Prints `8` for the second occurrence.

```actionscript
var text = "one two one";
trace(text.indexOf("one", 1));
```

[String.lastIndexOf](String.lastIndexOf.md) · [String.length](String.length.md) · [Provider guide](../../../flashVM/doc/STRING_LEGACY_SEARCH.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/String.html#indexOf%28%29)
