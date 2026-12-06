# flash.display.BitmapData.applyFilter

[Русский](../ru/flash.display.BitmapData.applyFilter.md)

Apply one raster effect to source pixels and write the result to the target. An effect such as blur can paint outside the original source rectangle.

## Syntax

```actionscript
target.applyFilter(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, filter:BitmapFilter):Number | undefined
```

## Parameters

- `sourceBitmap` — Live BitmapData in the same context. It may also be the destination.
- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `destPoint` — Destination pixel to align with the top-left corner of the requested source rectangle. Aligned clipping preserves the offset.
- `filter` — An implemented filter instance. FlashVM supports blur, color matrix, convolution, displacement, glow, shadow, bevel and the two gradient shades.

## Result and errors

FlashVM returns undefined on success. Some invalid resources yield −1; a shade effect on an opaque target gives −6. Unsupported filters and VM failures propagate. For a padded filter, use `generateFilterRect` and align the original source origin at `destPoint`.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Apply an identity color matrix. The target receives the unmodified red pixels at (1, 1). Output shows `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var color = flash.filters.ColorMatrixFilter();
target.applyFilter(source, source.rectangle, point, color);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [BitmapFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BitmapFilter.html) · [ColorMatrixFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html) · [Display filters / mask integration](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/bitmap_effects.cpp#L236) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#applyFilter%28%29)
