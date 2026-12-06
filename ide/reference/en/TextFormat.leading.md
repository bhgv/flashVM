# TextFormat.leading

[Русский](../ru/TextFormat.leading.md) · [TextFormat](TextFormat.md)

Extra baseline spacing in pixels. Positive values increase the gap. A negative value is valid when the resulting baseline step remains positive.

## Property

```actionscript
format.leading:Number
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.leading = 3;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/STANDARD_TEXT.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#leading)
