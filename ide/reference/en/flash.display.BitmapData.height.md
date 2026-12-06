# flash.display.BitmapData.height

[Русский](../ru/flash.display.BitmapData.height.md)

Read the number of pixel rows.

## Syntax

```actionscript
image.height:Number
```

## Result and errors

The property is read-only. A disposed image reports −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Create a 4 × 3 bitmap with per-pixel alpha. Output shows `3`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
trace(image.height);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.width](flash.display.BitmapData.width.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap.cpp#L282) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#height)
