# flash.filters.DropShadowFilter.alpha

[Русский](../ru/flash.filters.DropShadowFilter.alpha.md)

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
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.alpha = 1 / 2;
trace(filter.alpha);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.color](flash.filters.DropShadowFilter.color.md) · [flash.filters.DropShadowFilter.strength](flash.filters.DropShadowFilter.strength.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#alpha)
