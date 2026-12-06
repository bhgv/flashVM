# TextFormat.kerning

[Русский](../ru/TextFormat.kerning.md) · [TextFormat](TextFormat.md)

Enable font-defined spacing adjustments between pairs of glyphs. FlashVM starts a new TextFormat with kerning disabled. Shaping and the chosen font determine the actual differences.

## Property

```actionscript
format.kerning:Boolean
```

## Availability

Classic Flash Player 8–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.kerning = true;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_KERNING.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#kerning)
