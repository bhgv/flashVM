# flash.filters.GradientBevelFilter.blurY

[Русский](../ru/flash.filters.GradientBevelFilter.blurY.md)

Vertical blur diameter in pixels used to soften the effect's coverage.

## Syntax

```actionscript
filter.blurY:Number
```

## Result and errors

The default is 4. The renderer clamps the width to 0–255. Larger values can expand the vertical margin needed around the source. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `11`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.blurY = 11;
trace(filter.blurY);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.blurX](flash.filters.GradientBevelFilter.blurX.md) · [flash.filters.GradientBevelFilter.quality](flash.filters.GradientBevelFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#blurY)
