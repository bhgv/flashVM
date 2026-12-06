# TextFormat.size

[Русский](../ru/TextFormat.size.md) · [TextFormat](TextFormat.md)

Font size in pixels, from 1 through 4096 in FlashVM. The chosen font’s own metrics determine the visible height and ascent.

## Property

```actionscript
format.size:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.size = 18;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/STANDARD_TEXT.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#size)
