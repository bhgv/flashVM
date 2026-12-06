# TextFormat.indent

[Русский](../ru/TextFormat.indent.md) · [TextFormat](TextFormat.md)

Horizontal adjustment of the first line in pixels. Positive values push the first line inward. The resulting origin must stay within the field’s admitted geometry.

## Property

```actionscript
format.indent:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.indent = 8;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_INDENT.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#indent)
