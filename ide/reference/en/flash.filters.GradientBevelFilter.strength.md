# flash.filters.GradientBevelFilter.strength

[Русский](../ru/flash.filters.GradientBevelFilter.strength.md)

Strength multiplier for the shaded coverage. One is the ordinary unamplified strength.

## Syntax

```actionscript
filter.strength:Number
```

## Result and errors

The default is 1. FlashVM bounds the processed value to 0–255. Increasing it intensifies the effect. The alpha properties control color opacity independently. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `3`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.strength = 3;
trace(filter.strength);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.quality](flash.filters.GradientBevelFilter.quality.md) · [flash.filters.GradientBevelFilter.knockout](flash.filters.GradientBevelFilter.knockout.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#strength)
