# flash.filters.BevelFilter.angle

[Русский](../ru/flash.filters.BevelFilter.angle.md)

Direction in degrees. Zero points right, and positive angles rotate clockwise in the screen's Y-down coordinates.

## Syntax

```actionscript
filter.angle:Number
```

## Result and errors

Starts at 45 degrees. FlashVM bounds it to −360..360 for rendering. Use distance to control how far the offset extends. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `90`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.angle = 90;
trace(filter.angle);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.distance](flash.filters.BevelFilter.distance.md) · [flash.filters.BevelFilter.blurY](flash.filters.BevelFilter.blurY.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#angle)
