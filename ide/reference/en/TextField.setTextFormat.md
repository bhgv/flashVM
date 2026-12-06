# TextField.setTextFormat

[Русский](../ru/TextField.setTextFormat.md)

Apply the settings in format to the text already in the field. Null settings preserve the corresponding existing values.

## Syntax

```actionscript
field.setTextFormat(format:TextFormat):Void
```

## Contract

Pass a [TextFormat](TextFormat.md) from this context. Classic Flash also accepts one or two UTF-16 indices before the format. FlashVM’s uniform setter accepts the whole-field form. A missing font variant or unsupported setting can fail without changing the layout.

## Availability

Flash Player 6–8 · FlashVM text library

## Example

```actionscript
var format = new TextFormat();
format.size = 18;
field.setTextFormat(format);
```

[Provider guide](../../../flashVM/doc/STANDARD_TEXT.md)
