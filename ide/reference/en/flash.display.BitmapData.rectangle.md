# flash.display.BitmapData.rectangle

[Русский](../ru/flash.display.BitmapData.rectangle.md)

Read a fresh rectangle starting at (0, 0) with the bitmap dimensions.

## Syntax

```actionscript
image.rectangle:Rectangle
```

## Result and errors

The property is read-only. Editing the returned Rectangle leaves the bitmap unchanged. A disposed image reports −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Create a 4 × 3 bitmap with per-pixel alpha. Output shows `4`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var bounds = image.rectangle;
trace(bounds.width);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.fillRect](flash.display.BitmapData.fillRect.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap.cpp#L282) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#rectangle)
