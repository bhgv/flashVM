# TextFormat.color

[Русский](../ru/TextFormat.color.md) · [TextFormat](TextFormat.md)

Text ink as an integer RGB value in the range 0x000000–0xFFFFFF. Red occupies the highest byte. Set the field's opacity separately when needed.

## Property

```actionscript
format.color:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.color = 0x174C69;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/STANDARD_TEXT.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#color)
