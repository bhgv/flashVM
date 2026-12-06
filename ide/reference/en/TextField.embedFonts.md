# TextField.embedFonts

[Русский](../ru/TextField.embedFonts.md)

Switch between eligible embedded SWF outlines and a registered device face. Enabled fields look up the font and style in the available embedded catalogue.

## Syntax

```actionscript
field.embedFonts:Boolean
```

## Result and errors

Assign true to request the embedded face; false uses a registered fallback face. FlashVM prepares the font and layout before switching. A missing face can fail. The property reflects the current choice for the field.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `false`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
trace(field.embedFonts);
```

[TextField](TextField.md) · [TextField.getTextFormat](TextField.getTextFormat.md) · [TextField.setTextFormat](TextField.setTextFormat.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1877) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#embedFonts)
