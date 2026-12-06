# flash.filters.GlowFilter

[Русский](../ru/flash.filters.GlowFilter.md)

Paint a diffuse halo around the source or a glow along its interior edge. The distance is centered on the silhouette.

## Syntax

```actionscript
new flash.filters.GlowFilter([color:Number = 0xFF0000], [alpha:Number = 1], [blurX:Number = 6], [blurY:Number = 6], [strength:Number = 2], [quality:Number = 1], [inner:Boolean = false], [knockout:Boolean = false])
```

## Parameters

- `color` — Effect's packed RGB color `0xRRGGBB`. Default 0xFF0000.
- `alpha` — Opacity of the effect color, as a fraction from 0 to 1. This multiplies the coverage of the blurred silhouette.
- `blurX` — Horizontal blur diameter in pixels used to soften the effect's coverage. Default 6.
- `blurY` — Vertical blur diameter in pixels used to soften the effect's coverage. Default 6.
- `strength` — Strength multiplier for the shaded coverage. One is the ordinary unamplified strength. Default 2.
- `quality` — Number of blur passes used to shape the effect. The default is 1.
- `inner` — Select an interior effect when true or an exterior effect when false.
- `knockout` — Show the shaded effect with the source knocked out. The default is false.

## Result and errors

Returns a typed effect with normalized constructor options. Attach it to a display object's filters array or pass it to applyFilter on a transparent BitmapData. Use generateFilterRect to place effects with margins.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Use outer coverage on a four-pixel source. Output shows `true` when the result needs horizontal padding.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
var bounds = image.generateFilterRect(image.rectangle, filter);
trace(!!Math.max(0, bounds.width - image.width));
```

[flash.filters](flash.filters.md) · [flash.filters.GlowFilter.clone](flash.filters.GlowFilter.clone.md) · [flash.filters.GlowFilter.blurX](flash.filters.GlowFilter.blurX.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [flash.filters.GlowFilter.inner](flash.filters.GlowFilter.inner.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L77) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html)
