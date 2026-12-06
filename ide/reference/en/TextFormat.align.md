# TextFormat.align

[Русский](../ru/TextFormat.align.md) · [TextFormat](TextFormat.md)

Paragraph alignment. Use "left", "center" or "right". "justify" is available from Flash Player 8 and needs the justification-capable FlashVM profile.

## Property

```actionscript
format.align:String
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.align = "center";
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_JUSTIFY.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#align)
