# flash.filters.DropShadowFilter.color

[Русский](../ru/flash.filters.DropShadowFilter.color.md)

Effect's packed RGB color `0xRRGGBB`.

## Syntax

```actionscript
filter.color:Number
```

## Result and errors

The default is 0. Combine color with alpha for a tinted effect. The low 24 bits of the normalized color are used for rendering. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `65280`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.color = 65280;
trace(filter.color);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.alpha](flash.filters.DropShadowFilter.alpha.md) · [flash.filters.DropShadowFilter.strength](flash.filters.DropShadowFilter.strength.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#color)
