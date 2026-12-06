# flash.filters.GradientBevelFilter.colors

[Русский](../ru/flash.filters.GradientBevelFilter.colors.md)

Packed RGB colors for the gradient stops. Each position pairs with the corresponding entry in alphas and ratios.

## Syntax

```actionscript
filter.colors:Array
```

## Result and errors

FlashVM uses up to 15 shared positions. Set matching arrays before rendering. Cloning and applying to a scene copy the current ramp. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Change the brighter stop to green and inspect its packed RGB. Output shows `65280`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.colors = [0, 65280];
var colors = filter.colors;
trace(colors[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.alphas](flash.filters.GradientBevelFilter.alphas.md) · [flash.filters.GradientBevelFilter.ratios](flash.filters.GradientBevelFilter.ratios.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#colors)
