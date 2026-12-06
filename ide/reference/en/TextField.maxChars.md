# TextField.maxChars

[Русский](../ru/TextField.maxChars.md)

Set a maximum length for committed user input. New fields use 0, meaning no additional input limit.

## Syntax

```actionscript
field.maxChars:Number
```

## Result and errors

A positive limit is checked in UTF-16 units with the replaced selection excluded. Input inserts whole Unicode scalars. Programmatic writes use the field's own storage limits.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `6`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.maxChars = 6;
trace(field.maxChars);
```

[TextField](TextField.md) · [TextField.length](TextField.length.md) · [TextField.type](TextField.type.md) · [TextField.restrict](TextField.restrict.md) · [Provider guide](../../../flashVM/doc/INPUT_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_edit.cpp#L192) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#maxChars)
