# TextField.textWidth

[Русский](../ru/TextField.textWidth.md)

Read the measured text width in pixels. This is an advance of laid-out text, independent of horizontal scroll.

## Syntax

```actionscript
field.textWidth:Number
```

## Result and errors

Read-only. The value depends on registered font metrics, text, format and wrapping. The border and the four pixels of total field inset belong to the outer field box.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(!!field.textWidth);
```

[TextField](TextField.md) · [TextField._width](TextField._width.md) · [TextField.textHeight](TextField.textHeight.md) · [TextField.maxhscroll](TextField.maxhscroll.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2096) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#textWidth)
