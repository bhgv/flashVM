# flash.display.BitmapData.pixelDissolve

[Русский](../ru/flash.display.BitmapData.pixelDissolve.md)

Select and update a batch of pixels in a repeatable dissolve sequence. Call it across frames to gradually replace an area.

## Syntax

```actionscript
target.pixelDissolve(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, [randomSeed:Number = 0], [numberOfPixels:Number], [fillColor:Number = 0]):Number
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `randomSeed` — Initial seed or the continuation returned by the previous call on the same geometry. Defaults to 0.
- `numberOfPixels` — Finite nonnegative count per step. FlashVM floors it and limits it to the clipped area. When omitted, the count is one thirtieth of the clipped area, rounded down.
- `fillColor` — ARGB word used for a self-dissolve, when the source and destination are the same bitmap.

## Result and errors

Returns the continuation seed. With distinct bitmaps, selected pixels are copied; with a single bitmap they are filled and the destination point is ignored after reading. Empty areas return zero. The sequence follows FlashVM's deterministic permutation.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Dissolve the four source pixels in one step. Pass the returned seed to the next call for an animated dissolve. Output shows `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var next = target.pixelDissolve(source, source.rectangle, point, 0, 4);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.noise](flash.display.BitmapData.noise.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [Provider guide](../../../flashVM/doc/BITMAP_DISSOLVE.md) · [Implementation](../../../flashVM/src/standard/bitmap_dissolve.cpp#L59) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#pixelDissolve%28%29)
