# MovieClip.createTextField

[Русский](../ru/MovieClip.createTextField.md)

Add an editable or display-only TextField as a named child. It occupies the same depth table as other display objects.

## Syntax

```actionscript
parent.createTextField(instanceName:String, depth:Number, x:Number, y:Number, width:Number, height:Number):TextField
```

## Parameters

- `instanceName` — Instance name on the parent. Use a unique string without a NUL character.
- `depth` — Integer child depth in this parent, from −16384 through 1048575 in FlashVM. Use nonnegative depths for dynamically managed artwork.
- `x, y` — Position of the field's top-left corner in parent-local pixels.
- `width, height` — Field width and height in pixels. Use positive sizes sized for the desired text area.

## Result and errors

FlashVM returns the TextField and binds it by the instance name. A successful call replaces any object in the same slot. In classic Flash Player 6 and 7, read the field through its instance name; the return value is documented from Player 8.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Create a caption and assign its content. The trace shows `Ready`.

```actionscript
var label = _root.createTextField("caption", 12, 8, 8, 140, 24);
label.text = "Ready";
trace(label.text);
```

[MovieClip](MovieClip.md) · [TextField.text](TextField.text.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Provider guide](../../../flashVM/doc/STANDARD_TEXT.md) · [Implementation](../../../flashVM/src/standard/movieclip_text_attach.inc#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#createTextField%28%29)
