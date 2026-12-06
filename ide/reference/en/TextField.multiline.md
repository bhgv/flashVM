# TextField.multiline

[Русский](../ru/TextField.multiline.md)

Allow explicit line breaks to produce multiple visual lines. New dynamic fields default to false.

## Syntax

```actionscript
field.multiline:Boolean
```

## Result and errors

Enable it for paragraphs or multiline input. Use `wordWrap` as well when lines should wrap to the available width. With a fixed height, use vertical scrolling to see lower lines.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.multiline = true;
field.text = "First\nSecond";
trace(field.multiline);
```

[TextField](TextField.md) · [TextField.wordWrap](TextField.wordWrap.md) · [TextField.scroll](TextField.scroll.md) · [TextField.textHeight](TextField.textHeight.md) · [Provider guide](../../../flashVM/doc/TEXT_LAYOUT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2340) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#multiline)
