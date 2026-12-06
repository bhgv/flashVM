# flash.filters.DisplacementMapFilter.componentX

[Русский](../ru/flash.filters.DisplacementMapFilter.componentX.md)

Map channel for horizontal motion. Use 1 for red, 2 for green, 4 for blue, 8 for alpha, or 0 to disable this axis.

## Syntax

```actionscript
filter.componentX:Number
```

## Result and errors

A channel value of 128 is neutral for a supported component. Combine this setting with scaleX.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Configure a filter with a small map and read the selected option. Output shows `2`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
filter.componentX = 2;
trace(filter.componentX);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#componentX)
