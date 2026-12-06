# flash.display.BitmapData.getColorBoundsRect

[Русский](../ru/flash.display.BitmapData.getColorBoundsRect.md)

Find the smallest pixel rectangle enclosing every matching pixel, using a bit mask to select the channels that matter.

## Syntax

```actionscript
image.getColorBoundsRect(mask:Number, color:Number, [findColor:Boolean = true]):Rectangle
```

## Parameters

- `mask` — A 32-bit mask applied to the stored ARGB pixel. For example, `0x00FFFFFF` selects RGB.
- `color` — The 32-bit value compared with the masked pixel. FlashVM compares this value as supplied; prepare it with the same desired channel bits.
- `findColor` — True (default) includes equal values. False includes unequal values.

## Result and errors

Returns a new Rectangle including the entire last matching pixel. No match gives `(0, 0, 0, 0)`. A disposed receiver gives −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Locate the one red pixel by masking off the alpha byte. Output shows `2`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.setPixel32(2, 1, 255 * 16777216 + 16711680);
var bounds = image.getColorBoundsRect(16777215, 16711680);
trace(bounds.x);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [Provider guide](../../../flashVM/doc/BITMAP_COLOR_BOUNDS.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L244) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#getColorBoundsRect%28%29)
