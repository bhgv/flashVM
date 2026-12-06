# TextField.getScalarCount

[Русский](../ru/TextField.getScalarCount.md)

Count Unicode scalar values in the field's plain text. A supplementary scalar contributes one, regardless of its UTF-16 representation.

## Syntax

```actionscript
field.getScalarCount():Number
```

## Result and errors

Returns a nonnegative integer. Use this count for FlashVM's scalar caret and preview APIs. UTF-16-based APIs use `length`.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM with the text library.

## Example

The two calls print `3` scalars and `4` UTF-16 units for the same text.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(field.getScalarCount());
trace(field.length);
```

[TextField](TextField.md) · [TextField.length](TextField.length.md) · [TextField.getCaretX](TextField.getCaretX.md) · [TextField.setSelectionPreview](TextField.setSelectionPreview.md) · [String.scalarCount](String.scalarCount.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_preview_methods.inc#L8)
