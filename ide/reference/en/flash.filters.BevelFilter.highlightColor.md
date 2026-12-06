# flash.filters.BevelFilter.highlightColor

[Русский](../ru/flash.filters.BevelFilter.highlightColor.md)

Packed RGB used on the lit edge of the bevel.

## Syntax

```actionscript
filter.highlightColor:Number
```

## Result and errors

Defaults to white. Set highlightAlpha for the opacity and shadowColor for the opposing edge. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `16776960`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.highlightColor = 16776960;
trace(filter.highlightColor);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.highlightAlpha](flash.filters.BevelFilter.highlightAlpha.md) · [flash.filters.BevelFilter.shadowColor](flash.filters.BevelFilter.shadowColor.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#highlightColor)
