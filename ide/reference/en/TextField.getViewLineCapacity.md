# TextField.getViewLineCapacity

[Русский](../ru/TextField.getViewLineCapacity.md)

Compute the number of complete visual text lines that can fit in the viewport at the current style.

## Syntax

```actionscript
field.getViewLineCapacity():Number
```

## Result and errors

Returns the capacity, with a minimum of 1, even if the field is empty or shorter than the viewport. It uses measured line height and inner field geometry. Use `bottomScroll` for the index of the last displayed line.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM with the text library.

## Example

Run in a movie with a registered default font. Output shows `1`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._height = 8;
trace(field.getViewLineCapacity());
```

[TextField](TextField.md) · [TextField.bottomScroll](TextField.bottomScroll.md) · [TextField.textHeight](TextField.textHeight.md) · [TextField._height](TextField._height.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text_preview_methods.inc#L63)
