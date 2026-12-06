# flash.filters.GlowFilter.blurX

[Русский](../ru/flash.filters.GlowFilter.blurX.md)

Horizontal blur diameter in pixels used to soften the effect's coverage.

## Syntax

```actionscript
filter.blurX:Number
```

## Result and errors

The default is 6. The renderer clamps the width to 0–255. Larger values can expand the horizontal margin needed around the source. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `9`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.blurX = 9;
trace(filter.blurX);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.blurY](flash.filters.GlowFilter.blurY.md) · [flash.filters.GlowFilter.quality](flash.filters.GlowFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#blurX)
