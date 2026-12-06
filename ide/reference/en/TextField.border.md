# TextField.border

[Русский](../ru/TextField.border.md)

Show an outline around the field box. New fields start with this flag set to false.

## Syntax

```actionscript
field.border:Boolean
```

## Result and errors

Set true to show it. Change the RGB color with `borderColor`.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.border = true;
trace(field.border);
```

[TextField](TextField.md) · [TextField.borderColor](TextField.borderColor.md) · [TextField._visible](TextField._visible.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2972) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#border)
