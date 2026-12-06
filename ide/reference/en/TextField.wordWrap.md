# TextField.wordWrap

[Русский](../ru/TextField.wordWrap.md)

Wrap long text to the field's available inner width. The default is false.

## Syntax

```actionscript
field.wordWrap:Boolean
```

## Result and errors

Set true on a multiline field. Changing the width can reflow the text and change the scroll range. With `autoSize` enabled, wrapping keeps the width and fits the height.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field.wordWrap = true;
field._width = 36;
field.text = "Wrap a long label";
trace(field.wordWrap);
```

[TextField](TextField.md) · [TextField.multiline](TextField.multiline.md) · [TextField.autoSize](TextField.autoSize.md) · [TextField.maxscroll](TextField.maxscroll.md) · [Provider guide](../../../flashVM/doc/TEXT_LAYOUT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2340) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#wordWrap)
