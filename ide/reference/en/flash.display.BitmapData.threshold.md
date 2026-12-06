# flash.display.BitmapData.threshold

[Русский](../ru/flash.display.BitmapData.threshold.md)

Compare masked pixel values and recolor selected pixels. Useful for silhouettes and preparing replacement masks.

## Syntax

```actionscript
target.threshold(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, operation:String, threshold:Number, [color:Number = 0], [mask:Number = 0xFFFFFFFF], [copySource:Boolean = false]):Number
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `operation` — One of `<`, `<=`, `>`, `>=`, `==`, `!=`. The operands are unsigned 32-bit words.
- `threshold` — Comparison word; the same mask is applied to the source pixel and threshold.
- `color` — Replacement ARGB word on a match, default 0.
- `mask` — 32-bit mask, default all bits set.
- `copySource` — If true, copy nonmatching source pixels. False keeps their old destination values.

## Result and errors

Returns the number of eligible pixels that matched, including pixels already having the new color. An empty region gives 0. A source snapshot protects overlapping copies.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Compare only RGB and recolor red pixels blue. Output shows `4` matches and the new RGB `255`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var changed = target.threshold(source, source.rectangle, point, "==", 16711680, 255, 16777215);
trace(changed);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getColorBoundsRect](flash.display.BitmapData.getColorBoundsRect.md) · [flash.display.BitmapData.paletteMap](flash.display.BitmapData.paletteMap.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [Provider guide](../../../flashVM/doc/BITMAP_THRESHOLD.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L320) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#threshold%28%29)
