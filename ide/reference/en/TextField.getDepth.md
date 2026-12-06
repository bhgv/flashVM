# TextField.getDepth

[Русский](../ru/TextField.getDepth.md)

Read the public depth of the attached field in its parent's display list.

## Syntax

```actionscript
field.getDepth():Number
```

## Result and errors

Returns a signed integer for an attached text instance. A detached field or a field created directly by a host yields undefined in FlashVM.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Run in a movie with a registered default font. Output shows `12`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
trace(field.getDepth());
```

[TextField](TextField.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [TextField.removeTextField](TextField.removeTextField.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1683) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#getDepth%28%29)
