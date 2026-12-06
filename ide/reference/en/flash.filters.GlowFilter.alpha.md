# flash.filters.GlowFilter.alpha

[Русский](../ru/flash.filters.GlowFilter.alpha.md)

Opacity of the effect color, as a fraction from 0 to 1. This multiplies the coverage of the blurred silhouette.

## Syntax

```actionscript
filter.alpha:Number
```

## Result and errors

Starts at 1. Zero makes the effect color transparent. Rendering stores the normalized alpha in an 8-bit channel. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `0.5`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.alpha = 1 / 2;
trace(filter.alpha);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.color](flash.filters.GlowFilter.color.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#alpha)
