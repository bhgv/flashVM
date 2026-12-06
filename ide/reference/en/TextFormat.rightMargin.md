# TextFormat.rightMargin

[Русский](../ru/TextFormat.rightMargin.md) · [TextFormat](TextFormat.md)

Right paragraph inset in pixels. If word wrap is active, it reduces the width available to the line.

## Property

```actionscript
format.rightMargin:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.rightMargin = 12;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_INSETS.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#rightMargin)
