# flash.filters.GradientBevelFilter.ratios

[Русский](../ru/flash.filters.GradientBevelFilter.ratios.md)

Gradient stop positions in the range 0–255. Zero and 255 mark the ends of the ramp.

## Syntax

```actionscript
filter.ratios:Array
```

## Result and errors

Provide positions in increasing order for a predictable ramp. FlashVM retains up to 15 positions shared by all three stop arrays. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Bring both endpoints inward and read the higher stop. Output shows `224`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.ratios = [32, 224];
var positions = filter.ratios;
trace(positions[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.colors](flash.filters.GradientBevelFilter.colors.md) · [flash.filters.GradientBevelFilter.alphas](flash.filters.GradientBevelFilter.alphas.md) · [MovieClip.filters](MovieClip.filters.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#ratios)
