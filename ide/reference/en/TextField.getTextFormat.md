# TextField.getTextFormat

[Русский](../ru/TextField.getTextFormat.md)

Read the current text format for the entire field, one UTF-16 position, or a range.

## Syntax

```actionscript
field.getTextFormat():TextFormat
field.getTextFormat(beginIndex:Number):TextFormat
field.getTextFormat(beginIndex:Number, endIndex:Number):TextFormat
```

## Parameters

- `beginIndex` — Zero-based UTF-16 boundary before the first unit in the range. Use a boundary between complete Unicode scalars.
- `endIndex` — Exclusive UTF-16 end, at most `length`. A boundary splitting a surrogate pair is unsupported.

## Result and errors

Returns a new TextFormat. A single index selects one UTF-16 unit. For a range with differing per-span color, underline or size the corresponding result can be null. Empty, reversed, fractional or out-of-range explicit intervals fail. If a single UTF-16 index selects half of a supplementary character, use the whole pair.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Read the color of A after inserting a two-span label. Output shows `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.html = true;
field.htmlText = "<font color='#346799'>A</font>B";
var first = field.getTextFormat(0, 1);
trace(first.color);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [TextField.getNewTextFormat](TextField.getNewTextFormat.md) · [TextField.length](TextField.length.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1741) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#getTextFormat%28%29)
