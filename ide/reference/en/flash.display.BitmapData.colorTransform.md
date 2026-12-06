# flash.display.BitmapData.colorTransform

[Русский](../ru/flash.display.BitmapData.colorTransform.md)

Apply an independent multiplier and additive offset to each RGBA channel in a region.

## Syntax

```actionscript
image.colorTransform(rect:Rectangle, colorTransform:ColorTransform):Void
```

## Parameters

- `rect` — Area in bitmap pixels, clipped to the destination bounds.
- `colorTransform` — Four multipliers and four offsets from a ColorTransform. Offsets are measured in 8-bit channel units, including alpha.

## Result and errors

Returns no value on success. Channel results are clamped to 0–255; an opaque bitmap remains opaque. The transform object is read for this call and can later be reused.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Add 16 to green while retaining red and blue. Output shows `16715776`.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
var paint = flash.geom.ColorTransform(1, 1, 1, 1, 0, 16, 0, 0);
image.colorTransform(image.rectangle, paint);
trace(image.getPixel(0, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [ColorMatrixFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap.cpp#L462) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#colorTransform%28%29)
