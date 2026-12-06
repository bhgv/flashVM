# flash.filters.BevelFilter.shadowColor

[Русский](../ru/flash.filters.BevelFilter.shadowColor.md)

Packed RGB used on the dark edge of the bevel.

## Syntax

```actionscript
filter.shadowColor:Number
```

## Result and errors

Defaults to black. Set shadowAlpha for its opacity and highlightColor for the lit edge. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `255`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.shadowColor = 255;
trace(filter.shadowColor);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.shadowAlpha](flash.filters.BevelFilter.shadowAlpha.md) · [flash.filters.BevelFilter.highlightColor](flash.filters.BevelFilter.highlightColor.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#shadowColor)
