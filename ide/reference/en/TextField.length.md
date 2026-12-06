# TextField.length

[Русский](../ru/TextField.length.md)

Read the plain text's length in UTF-16 code units. A supplementary character occupies two units.

## Syntax

```actionscript
field.length:Number
```

## Result and errors

Read-only. Use this length for `replaceText` and formatting range endpoints. Use `getScalarCount` for a Unicode scalar index.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `4`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "A" + String.fromCharCode(55357, 56898) + "B";
trace(field.length);
```

[TextField](TextField.md) · [TextField.getScalarCount](TextField.getScalarCount.md) · [TextField.replaceText](TextField.replaceText.md) · [String.scalarOffset](String.scalarOffset.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2078) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#length)
