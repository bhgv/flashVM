# flash.display.BitmapData.merge

[Русский](../ru/flash.display.BitmapData.merge.md)

Interpolate corresponding source and destination RGBA channels with independent integer weights.

## Syntax

```actionscript
target.merge(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, redMult:Number, greenMult:Number, blueMult:Number, alphaMult:Number):Void
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `redMult, greenMult, blueMult, alphaMult` — Finite channel weights, truncated and clamped from 0 to 256. Zero retains the destination channel, 256 uses the source, and 128 averages the two.

## Result and errors

Returns no value on success. Each weighted result is divided by 256 and rounded down. Source and destination are clipped in alignment. Opaque targets retain alpha 255.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Average the red source channel 255 with destination channel 0 to get red 127. Output shows `8323072`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
target.merge(source, source.rectangle, point, 128, 0, 0, 0);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyChannel](flash.display.BitmapData.copyChannel.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.paletteMap](flash.display.BitmapData.paletteMap.md) · [Provider guide](../../../flashVM/doc/BITMAP_MERGE.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L429) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#merge%28%29)
