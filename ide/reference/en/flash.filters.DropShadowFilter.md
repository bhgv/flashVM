# flash.filters.DropShadowFilter

[Русский](../ru/flash.filters.DropShadowFilter.md)

Paint a blurred copy of the source silhouette at an angle and distance, then composite it with the original artwork.

## Syntax

```actionscript
new flash.filters.DropShadowFilter([distance:Number = 4], [angle:Number = 45], [color:Number = 0], [alpha:Number = 1], [blurX:Number = 4], [blurY:Number = 4], [strength:Number = 1], [quality:Number = 1], [inner:Boolean = false], [knockout:Boolean = false], [hideObject:Boolean = false])
```

## Parameters

- `distance` — Distance in pixels along the configured direction. A negative value reverses the offset.
- `angle` — Direction in degrees. Zero points right, and positive angles rotate clockwise in the screen's Y-down coordinates.
- `color` — Effect's packed RGB color `0xRRGGBB`. Default 0.
- `alpha` — Opacity of the effect color, as a fraction from 0 to 1. This multiplies the coverage of the blurred silhouette.
- `blurX` — Horizontal blur diameter in pixels used to soften the effect's coverage. Default 4.
- `blurY` — Vertical blur diameter in pixels used to soften the effect's coverage. Default 4.
- `strength` — Strength multiplier for the shaded coverage. One is the ordinary unamplified strength. Default 1.
- `quality` — Number of blur passes used to shape the effect. The default is 1.
- `inner` — Select an interior effect when true or an exterior effect when false.
- `knockout` — Show the shaded effect with the source knocked out. The default is false.
- `hideObject` — Show the drop shadow without the original source image.

## Result and errors

Returns a typed effect with normalized constructor options. Attach it to a display object's filters array or pass it to applyFilter on a transparent BitmapData. Use generateFilterRect to place effects with margins.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Use outer coverage on a four-pixel source. Output shows `true` when the result needs horizontal padding.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
var bounds = image.generateFilterRect(image.rectangle, filter);
trace(!!Math.max(0, bounds.width - image.width));
```

[flash.filters](flash.filters.md) · [flash.filters.DropShadowFilter.clone](flash.filters.DropShadowFilter.clone.md) · [flash.filters.DropShadowFilter.blurX](flash.filters.DropShadowFilter.blurX.md) · [flash.filters.DropShadowFilter.strength](flash.filters.DropShadowFilter.strength.md) · [flash.filters.DropShadowFilter.inner](flash.filters.DropShadowFilter.inner.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L77) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html)
