# TextField.background

[Русский](../ru/TextField.background.md)

Show a solid rectangle behind the text. New fields start with this flag set to false.

## Syntax

```actionscript
field.background:Boolean
```

## Result and errors

Set true to show it. Change the RGB color with `backgroundColor`.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `true`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.text = "Ready";
field.background = true;
trace(field.background);
```

[TextField](TextField.md) · [TextField.backgroundColor](TextField.backgroundColor.md) · [TextField._visible](TextField._visible.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2972) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#background)
