# TextField.textHeight

[Русский](../ru/TextField.textHeight.md)

Read the measured height of the laid-out text in pixels. The result accounts for visual lines and line spacing.

## Syntax

```actionscript
field.textHeight:Number
```

## Result and errors

Read-only. The height reflects all laid-out content, regardless of the current vertical scroll. Use `_height` for the overall field box.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(!!field.textHeight);
```

[TextField](TextField.md) · [TextField._height](TextField._height.md) · [TextField.textWidth](TextField.textWidth.md) · [TextField.maxscroll](TextField.maxscroll.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2096) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#textHeight)
