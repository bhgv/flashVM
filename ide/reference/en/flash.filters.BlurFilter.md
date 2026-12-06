# flash.filters.BlurFilter

[Русский](../ru/flash.filters.BlurFilter.md)

Soften a layer or bitmap by a separable box blur. Independent widths let you soften one axis more than the other.

## Syntax

```actionscript
new flash.filters.BlurFilter([blurX:Number = 4], [blurY:Number = 4], [quality:Number = 1])
```

## Parameters

- `blurX` — Horizontal box width in pixels. Defaults to 4, clamped to 0–255.
- `blurY` — Vertical box width in pixels. Defaults to 4, clamped to 0–255.
- `quality` — Number of passes, default 1. FlashVM truncates the value and clamps it to 0–15. Zero is an identity copy.

## Result and errors

Returns a filter that can be reused or cloned. Nonfinite numeric arguments fail. FlashVM filters temporary premultiplied planes and can expand the result with transparent margins. Use generateFilterRect to size the target.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

A single 5-pixel vertical blur adds two pixels above and below a 3-pixel image. Output shows `7`.

```actionscript
var image = flash.display.BitmapData(4, 3, false, 0);
var blur = flash.filters.BlurFilter(3, 5, 1);
var extent = image.generateFilterRect(image.rectangle, blur);
trace(extent.height);
```

[flash.filters](flash.filters.md) · [flash.filters.BlurFilter.blurX](flash.filters.BlurFilter.blurX.md) · [flash.filters.BlurFilter.blurY](flash.filters.BlurFilter.blurY.md) · [flash.filters.BlurFilter.quality](flash.filters.BlurFilter.quality.md) · [flash.filters.BlurFilter.clone](flash.filters.BlurFilter.clone.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/BLUR_FILTER.md) · [Implementation](../../../flashVM/src/standard/blur.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html)
