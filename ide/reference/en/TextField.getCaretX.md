# TextField.getCaretX

[Русский](../ru/TextField.getCaretX.md)

Read a shaped insertion position's horizontal advance on its visual line.

## Syntax

```actionscript
field.getCaretX(index:Number):Number
```

## Parameters

- `index` — Integer Unicode scalar offset from 0 to `getScalarCount()` inclusive. Use the count for the end of the field.

## Result and errors

Returns the horizontal position in pixels including alignment, before viewport scroll and the outer inset. It can fail for an invalid index or layout. Use the field position, gutter, and scroll when drawing a caret in stage space.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM with the text library.

## Example

Query the insertion advance after the first two letters of a left-aligned label. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(!!field.getCaretX(2));
```

[TextField](TextField.md) · [TextField.getScalarCount](TextField.getScalarCount.md) · [TextField.hscroll](TextField.hscroll.md) · [MovieClip.getTextScalarAtPoint](MovieClip.getTextScalarAtPoint.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text_display.inc#L122)
