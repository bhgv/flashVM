# TextField.text

[Русский](../ru/TextField.text.md)

Read or replace the plain Unicode text of the field. The text is laid out with its current format and the active viewport.

## Syntax

```actionscript
field.text:String
```

## Result and errors

The supplied content can contain at most 4096 Unicode scalars and 16384 UTF-8 bytes in FlashVM. Writes refresh layout and update an attached variable binding. Programmatic changes can notify scroll observers but do not generate `onChanged`. Use `htmlText` for supported markup.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `Ready`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
trace(field.text);
```

[TextField](TextField.md) · [TextField.htmlText](TextField.htmlText.md) · [TextField.length](TextField.length.md) · [TextField.replaceText](TextField.replaceText.md) · [TextField.variable](TextField.variable.md) · [TextField.onChanged](TextField.onChanged.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2248) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#text)
