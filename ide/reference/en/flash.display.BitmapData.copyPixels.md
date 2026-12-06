# flash.display.BitmapData.copyPixels

[Русский](../ru/flash.display.BitmapData.copyPixels.md)

Copy a rectangular block of pixels, with optional alpha masking and composition.

## Syntax

```actionscript
target.copyPixels(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, [alphaBitmap:BitmapData], [alphaPoint:Point], [mergeAlpha:Boolean = false]):Void
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `alphaBitmap` — Optional BitmapData whose alpha multiplies the source alpha. Its rectangle is clipped with the other buffers.
- `alphaPoint` — Top-left mask pixel aligned with the requested source rectangle. Defaults to (0, 0) with a mask.
- `mergeAlpha` — False replaces pixels in a transparent destination. True blends the source over the destination. An opaque destination blends and retains alpha 255.

## Result and errors

Returns no value on success. The source and mask are read from snapshots before any destination write, including self-overlap. Allocation failure preserves destination pixels.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Copy the red source into the larger target at (1, 1). Output shows `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
target.copyPixels(source, source.rectangle, point);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyChannel](flash.display.BitmapData.copyChannel.md) · [flash.display.BitmapData.draw](flash.display.BitmapData.draw.md) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_copy.cpp#L56) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#copyPixels%28%29)
