# TextField.maxscroll

[Русский](../ru/TextField.maxscroll.md)

Read the greatest valid first visible line. The numbering starts at 1.

## Syntax

```actionscript
field.maxscroll:Number
```

## Result and errors

Read-only. It is calculated from visual line count and how many lines can fit in the viewport. It is 1 when vertical scrolling is unnecessary.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `3`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field._height = 16;
field.text = "First\nSecond\nThird";
field.scroll = field.maxscroll;
trace(field.scroll);
```

[TextField](TextField.md) · [TextField.scroll](TextField.scroll.md) · [TextField.bottomScroll](TextField.bottomScroll.md) · [TextField.multiline](TextField.multiline.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1019) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#maxscroll)
