# String.scalarCount

[Русский](../ru/String.scalarCount.md)

Count Unicode scalar positions inside a UTF-16 range.

## Syntax

```actionscript
text.scalarCount([first:Number = 0[, last:Number]]):Number
```

## Parameters

- `first` — First UTF-16 position, clamped to the string. Defaults to zero.
- `last` — Exclusive UTF-16 end, clamped to the string. Defaults to the string length.

## Result and errors

Returns the number of characters in the range. A complete surrogate pair counts as one. A surrogate without its partner in the chosen range counts as one unit. A reversed range returns zero. A grapheme cluster can span several of the counted positions.

## Availability

FlashVM String extension for AVM1. It is available in local and paired contexts with the String library.

## Example

Prints `3` scalar positions and `4` UTF-16 units.

```actionscript
var smile = String.fromCharCode(55357, 56898);
var text = "A" + smile + "B";
trace(text.scalarCount());
trace(text.length);
```

[String.scalarOffset](String.scalarOffset.md) · [String.length](String.length.md) · [Provider guide](../../../flashVM/doc/STRING_SCALAR_COUNT.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc)
