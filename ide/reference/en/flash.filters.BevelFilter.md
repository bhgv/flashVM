# flash.filters.BevelFilter

[Русский](../ru/flash.filters.BevelFilter.md)

Combine directional highlight and shadow colors to give the edges a raised or recessed appearance.

## Syntax

```actionscript
new flash.filters.BevelFilter([distance:Number = 4], [angle:Number = 45], [highlightColor:Number = 0xFFFFFF], [highlightAlpha:Number = 1], [shadowColor:Number = 0], [shadowAlpha:Number = 1], [blurX:Number = 4], [blurY:Number = 4], [strength:Number = 1], [quality:Number = 1], [type:String = "inner"], [knockout:Boolean = false])
```

## Parameters

- `distance` — Distance in pixels along the configured direction. A negative value reverses the offset.
- `angle` — Direction in degrees. Zero points right, and positive angles rotate clockwise in the screen's Y-down coordinates.
- `highlightColor` — Packed RGB used on the lit edge of the bevel.
- `highlightAlpha` — Opacity of the bevel highlight, from 0 to 1.
- `shadowColor` — Packed RGB used on the dark edge of the bevel.
- `shadowAlpha` — Opacity of the bevel shadow, from 0 to 1.
- `blurX` — Horizontal blur diameter in pixels used to soften the effect's coverage. Default 4.
- `blurY` — Vertical blur diameter in pixels used to soften the effect's coverage. Default 4.
- `strength` — Strength multiplier for the shaded coverage. One is the ordinary unamplified strength. Default 1.
- `quality` — Number of blur passes used to shape the effect. The default is 1.
- `type` — Choose `inner`, `outer`, or `full` to place the effect relative to the source contour.
- `knockout` — Show the shaded effect with the source knocked out. The default is false.

## Result and errors

Returns a typed effect with normalized constructor options. Attach it to a display object's filters array or pass it to applyFilter on a transparent BitmapData. Use generateFilterRect to place effects with margins.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Use outer coverage on a four-pixel source. Output shows `true` when the result needs horizontal padding.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.type = "outer";
var bounds = image.generateFilterRect(image.rectangle, filter);
trace(!!Math.max(0, bounds.width - image.width));
```

[flash.filters](flash.filters.md) · [flash.filters.BevelFilter.clone](flash.filters.BevelFilter.clone.md) · [flash.filters.BevelFilter.blurX](flash.filters.BevelFilter.blurX.md) · [flash.filters.BevelFilter.strength](flash.filters.BevelFilter.strength.md) · [flash.filters.BevelFilter.type](flash.filters.BevelFilter.type.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_classes.cpp#L77) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html)
