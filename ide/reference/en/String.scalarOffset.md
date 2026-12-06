# String.scalarOffset

[Русский](../ru/String.scalarOffset.md)

Convert a scalar position to its UTF-16 offset in this string.

## Syntax

```actionscript
text.scalarOffset([count:Number = 0]):Number
```

## Parameters

- `count` — The number of scalar positions from the beginning. Omission or a negative count selects the beginning.

## Result and errors

Returns the corresponding zero-based position in UTF-16 units. A surrogate pair advances two units. A count beyond the end yields the string length. Pass this offset to [slice](String.slice.md) or an API taking UTF-16 positions.

## Availability

FlashVM String extension for AVM1. It is available in local and paired contexts with the String library.

## Example

Prints `3`, then `B`.

```actionscript
var smile = String.fromCharCode(55357, 56898);
var text = "A" + smile + "B";
var afterEmoji = text.scalarOffset(2);
trace(afterEmoji);
trace(text.slice(afterEmoji));
```

[String.scalarCount](String.scalarCount.md) · [String.slice](String.slice.md) · [Provider guide](../../../flashVM/doc/STRING_SCALAR_OFFSET.md) · [Implementation](../../../flashVM/src/standard/string_indexed.inc)
