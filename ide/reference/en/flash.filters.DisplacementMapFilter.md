# flash.filters.DisplacementMapFilter

[Русский](../ru/flash.filters.DisplacementMapFilter.md)

Use pixels of a second bitmap to offset the source sample coordinates. This creates ripple or warp effects without changing the source bitmap.

## Syntax

```actionscript
new flash.filters.DisplacementMapFilter(mapBitmap:BitmapData, mapPoint:Point, componentX:Number, componentY:Number, scaleX:Number, scaleY:Number, [mode:String = "wrap"], [color:Number = 0], [alpha:Number = 0])
```

## Parameters

- `mapBitmap` — Live bitmap supplying the displacement map. The filter holds a reference to it.
- `mapPoint` — Coordinates of the map's upper-left pixel relative to the source bitmap. The default is (0, 0).
- `componentX` — Map channel for horizontal motion. Use 1 for red, 2 for green, 4 for blue, 8 for alpha, or 0 to disable this axis.
- `componentY` — Map channel for vertical motion. Use 1 for red, 2 for green, 4 for blue, 8 for alpha, or 0 to disable this axis.
- `scaleX` — Horizontal displacement multiplier. In bitmap processing the X sample offset is `(component − 128) * scaleX / 256` pixels.
- `scaleY` — Vertical displacement multiplier. In bitmap processing the Y sample offset is `(component − 128) * scaleY / 256` pixels.
- `mode` — Out-of-source sampling mode. `wrap` repeats from the opposite edge, `clamp` uses the nearest edge, `ignore` uses the original pixel, and `color` uses the replacement.
- `color` — RGB value for out-of-range pixels in `color` mode. Defaults to black.
- `alpha` — Opacity in `color` mode. Defaults to 0 for transparent black with the default color.

## Result and errors

Returns a filter with a copied origin and a reference to the map. A source location corresponding to no map pixel keeps the original sample. A live map edit affects later applications. Bitmap filter bounds remain unchanged.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Use a map with red 192 and horizontal scale 4. Target pixel 0 samples source pixel 1. Output shows `65280`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var source = flash.display.BitmapData(4, 1, false, 0);
var target = flash.display.BitmapData(4, 1, false, 0);
source.setPixel(1, 0, 65280);
target.applyFilter(source, source.rectangle, origin, filter);
trace(target.getPixel(0, 0));
```

[flash.filters](flash.filters.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.filters.DisplacementMapFilter.componentX](flash.filters.DisplacementMapFilter.componentX.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.clone](flash.filters.DisplacementMapFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/displacement_filter.cpp#L246) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html)
