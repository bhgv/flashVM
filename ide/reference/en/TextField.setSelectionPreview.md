# TextField.setSelectionPreview

[Русский](../ru/TextField.setSelectionPreview.md)

Draw a selection and caret for a custom editor using the field's shaped layout. The preview is independent of interactive selection and focus.

## Syntax

```actionscript
field.setSelectionPreview(anchor:Number, caret:Number, fill:Number, ink:Number):Void
```

## Parameters

- `anchor` — Zero-based Unicode scalar offset of the selection anchor. Use −1 to hide the preview.
- `caret` — Unicode scalar offset of the moving endpoint, or −1 to hide the preview. Equal endpoints show only a caret.
- `fill` — Integer RGB color `0xRRGGBB` of the selection background.
- `ink` — Integer RGB color `0xRRGGBB` of the preview caret.

## Result and errors

Returns no value. Indices must be finite integers. For a visible preview use indices within the current scalar count. Painting follows the field's current layout and clipping; the call does not edit the text.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM with the text library.

## Example

In a window, select the middle three letters with the preview while leaving the text unchanged. Output shows `Ready`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.setSelectionPreview(1, 4, 10930941, 3434393);
trace(field.text);
```

[TextField](TextField.md) · [TextField.getScalarCount](TextField.getScalarCount.md) · [TextField.getCaretX](TextField.getCaretX.md) · [TextField.replaceSel](TextField.replaceSel.md) · [Provider guide](../../../flashVM/doc/INPUT_TEXT.md) · [Implementation](../../../flashVM/src/standard/text_preview_methods.inc#L25)
