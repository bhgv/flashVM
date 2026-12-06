# TextField.removeTextField

[Русский](../ru/TextField.removeTextField.md)

Detach a script-created TextField and free its depth in the parent.

## Syntax

```actionscript
field.removeTextField():Void
```

## Result and errors

Returns no value. FlashVM removes dynamically created fields at nonnegative depths. It leaves authored fields, negative depth fields and detached fields unchanged. A stored reference can keep the detached field alive; `getDepth` then yields undefined.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Remove the field and verify that the retained reference has no attached depth. Output shows `undefined`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field.removeTextField();
trace(field.getDepth());
```

[TextField](TextField.md) · [TextField.getDepth](TextField.getDepth.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [Provider guide](../../../flashVM/doc/SWF_AUTHORED_TEXT.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L1683) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#removeTextField%28%29)
