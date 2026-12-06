# TextField.textColor

[Русский](../ru/TextField.textColor.md)

Read or set the current base text color as a packed `0xRRGGBB` number.

## Syntax

```actionscript
field.textColor:Number
```

## Result and errors

Set an RGB value to recolor the field's text. Use `setTextFormat` with a range for a local color override, or `setNewTextFormat` to configure the insertion format.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.textColor = 3434393;
trace(field.textColor);
```

[TextField](TextField.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [TextField.setNewTextFormat](TextField.setNewTextFormat.md) · [TextField.backgroundColor](TextField.backgroundColor.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2067) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#textColor)
