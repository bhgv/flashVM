# flash.filters.DropShadowFilter.blurX

[Русский](../ru/flash.filters.DropShadowFilter.blurX.md)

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
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.blurX = 9;
trace(filter.blurX);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.blurY](flash.filters.DropShadowFilter.blurY.md) · [flash.filters.DropShadowFilter.quality](flash.filters.DropShadowFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#blurX)
