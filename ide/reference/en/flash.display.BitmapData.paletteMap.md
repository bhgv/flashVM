# flash.display.BitmapData.paletteMap

[Русский](../ru/flash.display.BitmapData.paletteMap.md)

Transform source pixels by looking up one contribution for each channel and summing the contributions.

## Syntax

```actionscript
target.paletteMap(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, [redArray:Array], [greenArray:Array], [blueArray:Array], [alphaArray:Array]):Void
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `redArray, greenArray, blueArray, alphaArray` — Optional 256-entry tables indexed by the corresponding 8-bit channel. Each entry contributes an entire word; omitted or null tables retain the channel's original contribution. Missing entries in a supplied table contribute zero.

## Result and errors

Returns no value on success. The four contributions are added modulo 2³². Lookup and snapshot finish before pixel writes; an opaque destination keeps alpha 255.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Make a fully red channel contribute blue instead by mapping only index 255. Output shows `255`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var redTable = [];
redTable[255] = 255;
target.paletteMap(source, source.rectangle, point, redTable);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyChannel](flash.display.BitmapData.copyChannel.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [flash.display.BitmapData.merge](flash.display.BitmapData.merge.md) · [Provider guide](../../../flashVM/doc/BITMAP_PALETTE_MAP.md) · [Implementation](../../../flashVM/src/standard/bitmap_ops.cpp#L498) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#paletteMap%28%29)
