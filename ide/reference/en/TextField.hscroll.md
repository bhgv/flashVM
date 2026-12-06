# TextField.hscroll

[Русский](../ru/TextField.hscroll.md)

The horizontal scroll offset in pixels. Zero shows the left edge of an unscrolled field.

## Syntax

```actionscript
field.hscroll:Number
```

## Result and errors

A finite number is truncated and clamped to 0 through `maxhscroll`. A positive offset moves content left in the field. An effective change can dispatch `onScroller`.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `5`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._width = 28;
field.text = "A label wider than its window";
field.hscroll = 5;
trace(field.hscroll);
```

[TextField](TextField.md) · [TextField.maxhscroll](TextField.maxhscroll.md) · [TextField.scroll](TextField.scroll.md) · [TextField.getCaretX](TextField.getCaretX.md) · [TextField.onScroller](TextField.onScroller.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2209) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#hscroll)
