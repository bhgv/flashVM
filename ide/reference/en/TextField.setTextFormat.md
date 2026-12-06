# TextField.setTextFormat

[Русский](../ru/TextField.setTextFormat.md)

Apply a format to text already in the field. Change the field's base style or apply a supported paint attribute to part of the text.

## Syntax

```actionscript
field.setTextFormat(format:TextFormat):Void
field.setTextFormat(beginIndex:Number, format:TextFormat):Void
field.setTextFormat(beginIndex:Number, endIndex:Number, format:TextFormat):Void
```

## Parameters

- `beginIndex` — Zero-based UTF-16 boundary before the first unit in the range. Use a boundary between complete Unicode scalars.
- `endIndex` — Exclusive UTF-16 end, at most `length`. A boundary splitting a surrogate pair is unsupported.
- `format` — A `TextFormat` object in the same context. Null or undefined settings leave the corresponding attributes as they were.

## Result and errors

Returns no value. With no indices or an interval covering the field, apply the supported format to all text. A true subrange can change color and underlining. Other changes in a subrange are unsupported. An empty interval is a no-op; invalid boundaries fail. Use `htmlText` for supported mixed sizes and faces.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Apply a new size to the whole caption, then read back the format of its first letter. Output shows `18`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
var style = field.getTextFormat();
style.size = 18;
field.setTextFormat(style);
var first = field.getTextFormat(0, 1);
trace(first.size);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [TextField.setNewTextFormat](TextField.setNewTextFormat.md) · [TextField.htmlText](TextField.htmlText.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1780) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#setTextFormat%28%29)
