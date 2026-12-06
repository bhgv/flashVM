# TextField.scroll

[Русский](../ru/TextField.scroll.md)

The one-based index of the first visible vertical line. New fields start at line 1.

## Syntax

```actionscript
field.scroll:Number
```

## Result and errors

A finite number is truncated and clamped from 1 to `maxscroll`. Setting an effective new position can dispatch `onScroller`. Wrapped lines count separately.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `2`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.scroll = 2;
trace(field.scroll);
```

[TextField](TextField.md) · [TextField.maxscroll](TextField.maxscroll.md) · [TextField.bottomScroll](TextField.bottomScroll.md) · [TextField.hscroll](TextField.hscroll.md) · [TextField.onScroller](TextField.onScroller.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2209) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#scroll)
