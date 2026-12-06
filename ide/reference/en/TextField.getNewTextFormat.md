# TextField.getNewTextFormat

[Русский](../ru/TextField.getNewTextFormat.md)

Read the format template for newly assigned or inserted text.

## Syntax

```actionscript
field.getNewTextFormat():TextFormat
```

## Result and errors

Returns an independent TextFormat snapshot. Edit the snapshot and assign it with `setNewTextFormat` to make the changes effective. Extra arguments are unsupported.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Read the template, edit the size, store it and read back a fresh copy. Output shows `18`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
var future = field.getNewTextFormat();
future.size = 18;
field.setNewTextFormat(future);
var saved = field.getNewTextFormat();
trace(saved.size);
```

[TextField](TextField.md) · [TextFormat](TextFormat.md) · [TextField.setNewTextFormat](TextField.setNewTextFormat.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1741) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#getNewTextFormat%28%29)
