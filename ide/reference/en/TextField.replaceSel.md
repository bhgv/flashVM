# TextField.replaceSel

[Русский](../ru/TextField.replaceSel.md)

Replace the live text selection, or insert at the caret when the selection is collapsed.

## Syntax

```actionscript
field.replaceSel(newText:String):Void
```

## Parameters

- `newText` — Unicode replacement string. Use an empty string to delete the selection.

## Result and errors

Returns no value. The caret moves after the inserted text. This programmatic edit uses the actual field selection and leaves the separate selection preview independent.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Focus an attached input field and select UTF-16 units 0–2 before replacing them. Output shows `Blue pen`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.type = "input";
field.text = "Red pen";
Selection.setFocus(field);
Selection.setSelection(0, 3);
field.replaceSel("Blue");
trace(field.text);
```

[TextField](TextField.md) · [TextField.replaceText](TextField.replaceText.md) · [TextField.setSelectionPreview](TextField.setSelectionPreview.md) · [Selection and focus](../../../flashVM/doc/SELECTION.md) · [Provider guide](../../../flashVM/doc/INPUT_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_edit.cpp#L359) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#replaceSel%28%29)
