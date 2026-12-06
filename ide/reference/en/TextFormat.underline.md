# TextFormat.underline

[Русский](../ru/TextFormat.underline.md) · [TextFormat](TextFormat.md)

Draw an underline using the font's underline position and thickness. It decorates the line without increasing text advance.

## Property

```actionscript
format.underline:Boolean
```

## Availability

Classic Flash Player 6–8 in the AVM1 range. FlashVM uses its text library with the restrictions above.

## Example

Use an existing TextField named label with text already assigned.

```actionscript
var format = new TextFormat();
format.underline = true;
label.setTextFormat(format);
```

[Implementation](../../../flashVM/doc/TEXT_UNDERLINE.md) · [Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/TextFormat.html#underline)
