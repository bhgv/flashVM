# flash.filters.DisplacementMapFilter.mapBitmap

[Русский](../ru/flash.filters.DisplacementMapFilter.mapBitmap.md)

Live bitmap supplying the displacement map. The filter holds a reference to it.

## Syntax

```actionscript
filter.mapBitmap:BitmapData
```

## Result and errors

Pixel writes can change the next application or scene capture. Keep the map available for the filter's lifetime.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Configure a filter with a small map and read the selected option. Output shows `2`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var second = flash.display.BitmapData(2, 1, false, 0);
filter.mapBitmap = second;
var saved = filter.mapBitmap;
trace(saved.width);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.clone](flash.filters.DisplacementMapFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#mapBitmap)
