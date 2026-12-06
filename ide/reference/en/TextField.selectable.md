# TextField.selectable

[Русский](../ru/TextField.selectable.md)

Controls whether the user can select text in this field with the pointer. The default is true.

## Syntax

```actionscript
field.selectable:Boolean
```

## Result and errors

Set false for captions that should not respond to pointer text selection. Editing policy is set separately by `type`.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `false`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.selectable = false;
trace(field.selectable);
```

[TextField](TextField.md) · [TextField.type](TextField.type.md) · [TextField.replaceSel](TextField.replaceSel.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2978) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#selectable)
