# TextField._height

[Русский](../ru/TextField._height.md)

Set or read the outer field height in pixels, including its text inset.

## Syntax

```actionscript
field._height:Number
```

## Result and errors

The value must be finite and between 0 and 1000000. With auto-sizing the measured layout can determine the field height. A viewport change can reflow text or change its scroll range.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `60`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._height = 60;
trace(field._height);
```

[TextField](TextField.md) · [TextField.textHeight](TextField.textHeight.md) · [TextField.autoSize](TextField.autoSize.md) · [TextField.wordWrap](TextField.wordWrap.md) · [Provider guide](../../../flashVM/doc/TEXT_AUTOSIZE.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2456) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_height)
