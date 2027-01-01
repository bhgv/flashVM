# flash.display.BitmapData.copyChannel

[Русский](../ru/flash.display.BitmapData.copyChannel.md)

Copy one selected source channel into one channel of the destination.

## Syntax

```actionscript
target.copyChannel(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, sourceChannel:Number, destChannel:Number):Void
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `sourceChannel, destChannel` — Select a single channel with red = 1, green = 2, blue = 4 or alpha = 8. Combined flags are skipped by FlashVM for this method.

## Result and errors

Returns no value on success. Traversal order preserves original channel values on overlap. Other channels are preserved and an opaque destination alpha remains 255.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Copy the source's red channel into the destination's blue channel at pixel (1, 1). Output shows `255`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
target.copyChannel(source, source.rectangle, point, 1, 4);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.merge](flash.display.BitmapData.merge.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L51) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#copyChannel%28%29)
