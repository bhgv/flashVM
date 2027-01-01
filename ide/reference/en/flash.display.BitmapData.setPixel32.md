# flash.display.BitmapData.setPixel32

[Русский](../ru/flash.display.BitmapData.setPixel32.md)

Write the ARGB value of a single pixel.

## Syntax

```actionscript
image.setPixel32(x:Number, y:Number, color:Number):Void
```

## Parameters

- `x, y` — Coordinates in bitmap pixels, with (0, 0) at top left. FlashVM truncates fractional coordinates toward zero.
- `color` — Packed `0xAARRGGBB` color interpreted as a 32-bit word. An opaque bitmap stores alpha 255.

## Result and errors

Returns no value on success. A point outside the bitmap is skipped. A disposed receiver yields −1. The supplied alpha is used on a transparent bitmap.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Write a blue pixel with alpha 64. Output shows `1073742079`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.setPixel32(1, 0, 64 * 16777216 + 255);
trace(image.getPixel32(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.setPixel](flash.display.BitmapData.setPixel.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#setPixel32%28%29)
