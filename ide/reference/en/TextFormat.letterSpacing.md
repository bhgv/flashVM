# TextFormat.letterSpacing

[Русский](../ru/TextFormat.letterSpacing.md) · [TextFormat](TextFormat.md)

Signed additional spacing between glyphs, in pixels. FlashVM accepts fractional spacing in its supported one-glyph-per-scalar layout. Complex clusters may be rejected.

## Property

```actionscript
format.letterSpacing:Number
```

## Availability

Classic Flash Player 8–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.letterSpacing = 0.5;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_SPACING.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#letterSpacing)
