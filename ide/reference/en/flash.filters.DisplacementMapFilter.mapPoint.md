# flash.filters.DisplacementMapFilter.mapPoint

[Русский](../ru/flash.filters.DisplacementMapFilter.mapPoint.md)

Coordinates of the map's upper-left pixel relative to the source bitmap. The default is (0, 0).

## Syntax

```actionscript
filter.mapPoint:Point
```

## Result and errors

Assignment copies the point coordinates. Reading returns a detached Point, so set the property again after editing the copy.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Configure a filter with a small map and read the selected option. Output shows `2`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var point = flash.geom.Point(2, 1);
filter.mapPoint = point;
point.x = 8;
var saved = filter.mapPoint;
trace(saved.x);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#mapPoint)
