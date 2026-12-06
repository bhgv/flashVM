# TextField.backgroundColor

[Русский](../ru/TextField.backgroundColor.md)

The packed RGB color for a solid rectangle behind the text.

## Syntax

```actionscript
field.backgroundColor:Number
```

## Result and errors

Write a `0xRRGGBB` number. The default is white (16777215). Set `background` to true to show it.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `3434393`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.background = true;
field.backgroundColor = 3434393;
trace(field.backgroundColor);
```

[TextField](TextField.md) · [TextField.background](TextField.background.md) · [TextField.textColor](TextField.textColor.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2984) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#backgroundColor)
