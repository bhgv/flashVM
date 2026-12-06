# flash.filters.DisplacementMapFilter.scaleX

[Русский](../ru/flash.filters.DisplacementMapFilter.scaleX.md)

Horizontal displacement multiplier. In bitmap processing the X sample offset is `(component − 128) * scaleX / 256` pixels.

## Syntax

```actionscript
filter.scaleX:Number
```

## Result and errors

The default is 0 and FlashVM clamps to ±65535. A negative multiplier reverses the sampling direction.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Configure a filter with a small map and read the selected option. Output shows `8`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
filter.scaleX = 8;
trace(filter.scaleX);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#scaleX)
