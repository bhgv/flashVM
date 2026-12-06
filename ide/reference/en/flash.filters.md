# flash.filters

[Русский](../ru/flash.filters.md)

Flash Player 8's filter classes process BitmapData pixels and MovieClip, Button and TextField layers. [BitmapFilter](flash.filters.BitmapFilter.md) is their common base. A concrete filter selects the raster operation.

## Effects

| Effect | Class |
| --- | --- |
| Blur | [BlurFilter](flash.filters.BlurFilter.md) |
| Channel transformation | [ColorMatrixFilter](flash.filters.ColorMatrixFilter.md), [ConvolutionFilter](flash.filters.ConvolutionFilter.md) |
| Displacement by a map | [DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) |
| Shadow and glow | [DropShadowFilter](flash.filters.DropShadowFilter.md), [GlowFilter](flash.filters.GlowFilter.md), [GradientGlowFilter](flash.filters.GradientGlowFilter.md) |
| Bevel | [BevelFilter](flash.filters.BevelFilter.md), [GradientBevelFilter](flash.filters.GradientBevelFilter.md) |

## Applying filters and finding bounds

For display objects, assign a filter array through [MovieClip.filters](MovieClip.filters.md) or [TextField.filters](TextField.filters.md). Entries run in array order. Reading and assigning the array copy the effect settings. Assign the updated array again to apply changes.

For BitmapData, call [applyFilter](flash.display.BitmapData.applyFilter.md). Estimate the padding before allocating the target with [generateFilterRect](flash.display.BitmapData.generateFilterRect.md). One pass of 3-pixel blur adds a pixel on each side of a 4 × 3 bitmap. The output bounds begin at (−1, −1) and measure 6 × 5.

![BlurFilter source and output rectangles](../images/filter-bounds-en.svg)

## Example

Add a green glow to a blue swatch. Read the filter array, increase the horizontal blur of the copy, and assign it again. Output shows `12`. Clear effects by assigning an empty array, `preview.filters = []`.

```actionscript
var preview = _root.createEmptyMovieClip("preview", 12);
preview.beginFill(3434393);
preview.moveTo(20, 20);
preview.lineTo(120, 20);
preview.lineTo(120, 60);
preview.lineTo(20, 60);
preview.endFill();
var glow = flash.filters.GlowFilter(65280, 1, 7, 7);
preview.filters = [glow];
var changes = preview.filters;
var effect = changes[0];
effect.blurX = 12;
preview.filters = changes;
var applied = preview.filters;
var saved = applied[0];
trace(saved.blurX);
```

## Availability

Flash Player 8 and FlashVM AVM1. The examples call the FlashVM native factories directly. Classic ActionScript 2 uses `new` for construction. Scene display uses a raster backend. BitmapData shadows and bevels require an alpha-capable target.

[Display filters and masks](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Display filter binding](../../../flashVM/src/standard/clip_filters.cpp) · [Flash AS2 package](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/package-detail.html)
