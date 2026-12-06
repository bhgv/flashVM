# TextField._y

[Русский](../ru/TextField._y.md)

The vertical position of the field's outer box in parent-local pixels.

## Syntax

```actionscript
field._y:Number
```

## Result and errors

FlashVM accepts finite positions from −1000000 to 1000000. A position write moves the field; its inner scrolling is independent.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `28`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._y = 28;
trace(field._y);
```

[TextField](TextField.md) · [TextField._x](TextField._x.md) · [TextField.autoSize](TextField.autoSize.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Provider guide](../../../flashVM/doc/TEXT_AUTOSIZE.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2424) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_y)
