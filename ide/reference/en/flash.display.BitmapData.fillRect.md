# flash.display.BitmapData.fillRect

[Русский](../ru/flash.display.BitmapData.fillRect.md)

Fill a rectangular area with one ARGB color. The rectangle is clipped to the bitmap.

## Syntax

```actionscript
image.fillRect(rect:Rectangle, color:Number):Void
```

## Parameters

- `rect` — A rectangle in local pixels. For a finite positive size, FlashVM floors both the start and end coordinates and clips to the bitmap.
- `color` — Packed `0xAARRGGBB` color interpreted as a 32-bit word. An opaque bitmap stores alpha 255.

## Result and errors

Returns no value on success. An empty intersection leaves the bitmap unchanged. A disposed bitmap yields −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Fill two pixels in the middle row with opaque green. Output shows `65280`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var rect = flash.geom.Rectangle(1, 1, 2, 1);
image.fillRect(rect, 255 * 16777216 + 65280);
trace(image.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [flash.display.BitmapData.floodFill](flash.display.BitmapData.floodFill.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L189) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#fillRect%28%29)
