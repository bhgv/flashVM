# TextField.setNewTextFormat

[Русский](../ru/TextField.setNewTextFormat.md)

Set the formatting template for text subsequently entered or assigned to an empty field.

## Syntax

```actionscript
field.setNewTextFormat(format:TextFormat):Void
```

## Contract

Pass a [TextFormat](TextFormat.md) with the desired future settings. The field stores its own copy. Use [setTextFormat](TextField.setTextFormat.md) to apply settings to the current text immediately. The call returns no value.

## Availability

Flash Player 6–8 · FlashVM text library

## Example

```actionscript
var format = new TextFormat();
format.color = 0x246D87;
field.setNewTextFormat(format);
field.text = "New text";
```

[Provider guide](../../../flashVM/doc/STANDARD_TEXT.md)
