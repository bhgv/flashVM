# flash.display.BitmapData.setPixel

[Русский](../ru/flash.display.BitmapData.setPixel.md)

Write the RGB value of a single pixel.

## Syntax

```actionscript
image.setPixel(x:Number, y:Number, color:Number):Void
```

## Parameters

- `x, y` — Coordinates in bitmap pixels, with (0, 0) at top left. FlashVM truncates fractional coordinates toward zero.
- `color` — Packed RGB `0xRRGGBB`. This operation preserves the pixel's existing alpha.

## Result and errors

Returns no value on success. A point outside the bitmap is skipped. A disposed receiver yields −1. The existing alpha is preserved even on a transparent bitmap.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Set blue in an image with alpha 128. Reading back ARGB shows the preserved alpha. Output shows `-2147483393`.

```actionscript
var image = flash.display.BitmapData(2, 2, true, 128 * 16777216);
image.setPixel(1, 0, 255);
trace(image.getPixel32(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#setPixel%28%29)
