# flash.filters.GradientGlowFilter.blurX

[Русский](../ru/flash.filters.GradientGlowFilter.blurX.md)

Horizontal blur diameter in pixels used to soften the effect's coverage.

## Syntax

```actionscript
filter.blurX:Number
```

## Result and errors

The default is 4. The renderer clamps the width to 0–255. Larger values can expand the horizontal margin needed around the source. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `9`.

```actionscript
var filter = flash.filters.GradientGlowFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.blurX = 9;
trace(filter.blurX);
```

[flash.filters.GradientGlowFilter](flash.filters.GradientGlowFilter.md) · [flash.filters.GradientGlowFilter.blurY](flash.filters.GradientGlowFilter.blurY.md) · [flash.filters.GradientGlowFilter.quality](flash.filters.GradientGlowFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientGlowFilter.html#blurX)
