# TextField.maxhscroll

[Русский](../ru/TextField.maxhscroll.md)

Read the greatest horizontal scroll offset in pixels.

## Syntax

```actionscript
field.maxhscroll:Number
```

## Result and errors

Read-only. This is the ceiling of horizontal overflow beyond the usable viewport. No overflow gives 0. Changes in wrapping, width or format can change this limit.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._width = 28;
field.text = "A label wider than its window";
trace(!!field.maxhscroll);
```

[TextField](TextField.md) · [TextField.hscroll](TextField.hscroll.md) · [TextField.textWidth](TextField.textWidth.md) · [TextField.wordWrap](TextField.wordWrap.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1019) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#maxhscroll)
