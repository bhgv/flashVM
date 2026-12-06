# TextFormat.leftMargin

[Русский](../ru/TextFormat.leftMargin.md) · [TextFormat](TextFormat.md)

Left paragraph inset in pixels. Wrapping accounts for this inset together with rightMargin and blockIndent.

## Property

```actionscript
format.leftMargin:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.leftMargin = 12;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_INSETS.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#leftMargin)
