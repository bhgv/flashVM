# flash.filters.GlowFilter.quality

[Русский](../ru/flash.filters.GlowFilter.quality.md)

Number of blur passes used to shape the effect. The default is 1.

## Syntax

```actionscript
filter.quality:Number
```

## Result and errors

FlashVM truncates and bounds the rendered count to 0–31. More passes smooth the edge and consume additional raster work. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `2`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.quality = 2;
trace(filter.quality);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.blurX](flash.filters.GlowFilter.blurX.md) · [flash.filters.GlowFilter.blurY](flash.filters.GlowFilter.blurY.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#quality)
