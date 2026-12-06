# TextField.setNewTextFormat

[Русский](../ru/TextField.setNewTextFormat.md)

Set the formatting template used by later text assignment and insertion into an empty field.

## Syntax

```actionscript
field.setNewTextFormat(format:TextFormat):Void
```

## Parameters

- `format` — A `TextFormat` object in the same context. Null or undefined settings leave the corresponding attributes as they were.

## Result and errors

Returns no value. The field stores its own copy. Existing text keeps its current visible style until changed or explicitly reformatted. Missing faces and unsupported options can cause an error before the template is saved.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Change the template before assigning the caption, then read the current format. Output shows `18`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var format = field.getNewTextFormat();
format.size = 18;
field.setNewTextFormat(format);
field.text = "Ready";
var applied = field.getTextFormat();
trace(applied.size);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.getNewTextFormat](TextField.getNewTextFormat.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1780) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#setNewTextFormat%28%29)
