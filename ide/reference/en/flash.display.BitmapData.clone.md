# flash.display.BitmapData.clone

[Русский](../ru/flash.display.BitmapData.clone.md)

Create an independent bitmap with the same dimensions, transparency policy and pixels.

## Syntax

```actionscript
image.clone():BitmapData
```

## Result and errors

Writing or disposing of the copy leaves the original unchanged. A disposed receiver returns −1. Allocation errors propagate.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Paint only the cloned pixel blue. Output shows `16711680` for the red original and `255` for the blue copy.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
var copy = image.clone();
copy.setPixel(0, 0, 255);
trace(image.getPixel(0, 0));
trace(copy.getPixel(0, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L22) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#clone%28%29)
