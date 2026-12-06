# TextField._alpha

[Русский](../ru/TextField._alpha.md)

Opacity of the text field's glyphs and decoration, in percent. New fields start at 100.

## Syntax

```actionscript
field._alpha:Number
```

## Result and errors

Use 0 for transparent and 100 for fully opaque. The scene also applies inherited alpha and color transforms.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `50`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._alpha = 50;
trace(field._alpha);
```

[TextField](TextField.md) · [TextField._visible](TextField._visible.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2980) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_alpha)
