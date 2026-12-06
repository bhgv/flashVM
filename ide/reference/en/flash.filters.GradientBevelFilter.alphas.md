# flash.filters.GradientBevelFilter.alphas

[Русский](../ru/flash.filters.GradientBevelFilter.alphas.md)

Opacity at each gradient stop, with values from 0 to 1.

## Syntax

```actionscript
filter.alphas:Array
```

## Result and errors

Values are normalized to an alpha byte when the ramp is captured. Indices correspond to the same colors and ratios. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Set the last stop to half opacity. Output shows `0.5`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.alphas = [0, 1 / 2];
var alphas = filter.alphas;
trace(alphas[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.colors](flash.filters.GradientBevelFilter.colors.md) · [flash.filters.GradientBevelFilter.ratios](flash.filters.GradientBevelFilter.ratios.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#alphas)
