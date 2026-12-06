# TextFormat.blockIndent

[Русский](../ru/TextFormat.blockIndent.md) · [TextFormat](TextFormat.md)

Horizontal indent of the entire paragraph in pixels. FlashVM adds it to leftMargin for every line. indent adds a separate offset to the first line.

## Property

```actionscript
format.blockIndent:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.blockIndent = 16;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_INSETS.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#blockIndent)
