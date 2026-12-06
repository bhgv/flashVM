# TextField._visible

[Русский](../ru/TextField._visible.md)

Controls whether the field is visible in the scene. The default is true.

## Syntax

```actionscript
field._visible:Boolean
```

## Result and errors

A hidden field retains its text, format and position. Show it again by setting true.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `false`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._visible = false;
trace(field._visible);
```

[TextField](TextField.md) · [TextField._alpha](TextField._alpha.md) · [TextField.text](TextField.text.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2979) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_visible)
