# flash.text.TextField.setTextFormat

[Русский](../ru/flash.text.TextField.setTextFormat.md)

Apply a [TextFormat](flash.text.TextFormat.md) to text already in a [TextField](flash.text.TextField.md).

## Syntax

```actionscript
setTextFormat(format:TextFormat, beginIndex:int = -1, endIndex:int = -1):void
```

## Parameters

- `format` supplies the attributes to change. Attributes left unset retain their previous values.
- `beginIndex` is the first UTF-16 position, starting at zero.
- `endIndex` is the first UTF-16 position beyond the range. Leave both indices at `-1` to format the entire field. Pass only the start index to format one character.

## Result and errors

The method returns `void`. Call the method after inserting the text. Out-of-range positions can raise a range error. FlashVM supports color and underline on subranges. Use `defaultTextFormat` to set the style for future text.

## Example

```actionscript
var style:TextFormat = new TextFormat();
style.color = 0x155979;
field.setTextFormat(style, 0, 3);
```

The movie underlines and colors the first character of `Draft`. The output checks the field's length and the color returned by [getTextFormat](flash.text.TextField.getTextFormat.md).
