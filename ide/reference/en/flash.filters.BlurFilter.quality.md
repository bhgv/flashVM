# flash.filters.BlurFilter.quality

[Русский](../ru/flash.filters.BlurFilter.quality.md)

Select how many separable box passes are executed.

## Syntax

```actionscript
filter.quality:Number
```

## Result and errors

Defaults to 1. FlashVM floors finite input and clamps to 0–15. A zero-pass filter leaves pixels unchanged. Higher values expand the blur support and increase raster work.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Assign a fractional count and read back the normalized value. Output shows `2`.

```actionscript
var filter = flash.filters.BlurFilter(3, 3);
filter.quality = 5 / 2;
trace(filter.quality);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.BlurFilter.blurX](flash.filters.BlurFilter.blurX.md) · [flash.filters.BlurFilter.blurY](flash.filters.BlurFilter.blurY.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/BLUR_FILTER.md) · [Implementation](../../../flashVM/src/standard/blur.cpp#L18) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#quality)
