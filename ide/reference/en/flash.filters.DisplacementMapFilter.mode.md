# flash.filters.DisplacementMapFilter.mode

[Русский](../ru/flash.filters.DisplacementMapFilter.mode.md)

Out-of-source sampling mode. `wrap` repeats from the opposite edge, `clamp` uses the nearest edge, `ignore` uses the original pixel, and `color` uses the replacement.

## Syntax

```actionscript
filter.mode:String
```

## Result and errors

The default is `wrap`. An unrecognized name also selects wrap in FlashVM.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Configure a filter with a small map and read the selected option. Output shows `clamp`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
filter.mode = "clamp";
trace(filter.mode);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mapPoint](flash.filters.DisplacementMapFilter.mapPoint.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#mode)
