# TextField.bottomScroll

[Русский](../ru/TextField.bottomScroll.md)

Read the one-based index of the bottom fully fitting visual line at the current scroll position.

## Syntax

```actionscript
field.bottomScroll:Number
```

## Result and errors

Read-only. At minimum the top line is counted, including in a very small viewport. Numbering follows laid-out lines, including wrapped and empty lines.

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
trace(field.bottomScroll);
```

[TextField](TextField.md) · [TextField.scroll](TextField.scroll.md) · [TextField.maxscroll](TextField.maxscroll.md) · [TextField.getViewLineCapacity](TextField.getViewLineCapacity.md) · [Provider guide](../../../flashVM/doc/TEXT_SCROLL.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1019) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#bottomScroll)
