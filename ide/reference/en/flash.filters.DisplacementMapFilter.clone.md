# flash.filters.DisplacementMapFilter.clone

[Русский](../ru/flash.filters.DisplacementMapFilter.clone.md)

Copy the filter as a separate DisplacementMapFilter instance.

## Syntax

```actionscript
filter.clone():DisplacementMapFilter
```

## Result and errors

Returns independent option values and a copied map origin. Both filters retain the same live BitmapData map. Clone the map separately if its pixels need to diverge.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the copied scale and inspect the original. Output shows `4`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var copy = filter.clone();
copy.scaleX = 2;
trace(filter.scaleX);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L272) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#clone%28%29)
