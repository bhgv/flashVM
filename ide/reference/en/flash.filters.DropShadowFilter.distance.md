# flash.filters.DropShadowFilter.distance

[Русский](../ru/flash.filters.DropShadowFilter.distance.md)

Distance in pixels along the configured direction. A negative value reverses the offset.

## Syntax

```actionscript
filter.distance:Number
```

## Result and errors

Starts at 4. FlashVM bounds the rendered offset to −32767..32767. Adjust the angle to move the effect around the source. Edit a filter obtained from `filters` and assign the array again to update a painted layer.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. BitmapData shade effects use a transparent target.

## Example

Configure the effect instance before assigning it to the display layer. Output shows `6`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.distance = 6;
trace(filter.distance);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.angle](flash.filters.DropShadowFilter.angle.md) · [flash.filters.DropShadowFilter.blurX](flash.filters.DropShadowFilter.blurX.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#distance)
