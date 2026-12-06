# TextField.autoSize

[Русский](../ru/TextField.autoSize.md)

Fit the field box automatically to its content. A new dynamic field has mode `none`.

## Syntax

```actionscript
field.autoSize:Object
```

## Result and errors

Write `left`, `center` or `right` to preserve the corresponding horizontal anchor as the field grows or shrinks. As a Boolean, true means `left` and false means `none`. With `wordWrap` enabled, keep the current width and fit height. The top position stays fixed.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `center`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.autoSize = "center";
field.text = "Fit the caption";
trace(field.autoSize);
```

[TextField](TextField.md) · [TextField._width](TextField._width.md) · [TextField._height](TextField._height.md) · [TextField.wordWrap](TextField.wordWrap.md) · [TextField.textWidth](TextField.textWidth.md) · [Provider guide](../../../flashVM/doc/TEXT_AUTOSIZE.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2372) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#autoSize)
