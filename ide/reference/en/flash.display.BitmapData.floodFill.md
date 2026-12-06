# flash.display.BitmapData.floodFill

[Русский](../ru/flash.display.BitmapData.floodFill.md)

Replace the four-neighbour region of pixels that exactly match the starting pixel's ARGB.

## Syntax

```actionscript
image.floodFill(x:Number, y:Number, color:Number):Void
```

## Parameters

- `x, y` — Coordinates in bitmap pixels, with (0, 0) at top left. FlashVM truncates fractional coordinates toward zero.
- `color` — Packed `0xAARRGGBB` color interpreted as a 32-bit word. An opaque bitmap stores alpha 255.

## Result and errors

Returns no value on success. Diagonally adjacent pixels only join the area if connected through their sides. Outside seeds are skipped. The fill is prepared before it replaces pixels, so a resource failure preserves the old image.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

A red separator keeps the flood from reaching the pixel on the right. Output shows `255`, then `0`.

```actionscript
var image = flash.display.BitmapData(3, 1, false, 0);
image.setPixel(1, 0, 16711680);
image.floodFill(0, 0, 255);
trace(image.getPixel(0, 0));
trace(image.getPixel(2, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.fillRect](flash.display.BitmapData.fillRect.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.getColorBoundsRect](flash.display.BitmapData.getColorBoundsRect.md) · [Provider guide](../../../flashVM/doc/BITMAP_FLOOD_FILL.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L135) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#floodFill%28%29)
