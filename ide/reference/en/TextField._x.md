# TextField._x

[Русский](../ru/TextField._x.md)

The horizontal position of the field's outer box in parent-local pixels.

## Syntax

```actionscript
field._x:Number
```

## Result and errors

FlashVM accepts finite positions from −1000000 to 1000000. A position write moves the field; its inner scrolling is independent.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM with the text library.

## Example

Create a field in a movie with a registered default font. Output shows `28`.

```actionscript
var field = _root.createTextField("caption", 12, 8, 8, 90, 24);
field._x = 28;
trace(field._x);
```

[TextField](TextField.md) · [TextField._y](TextField._y.md) · [TextField.autoSize](TextField.autoSize.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Provider guide](../../../flashVM/doc/TEXT_AUTOSIZE.md) · [Implementation](../../../flashVM/src/standard/text.cpp#L2424) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/TextField.html#_x)
