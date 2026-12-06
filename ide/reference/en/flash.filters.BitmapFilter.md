# flash.filters.BitmapFilter

[Русский](../ru/flash.filters.BitmapFilter.md)

The shared base of Flash's typed raster filters. It defines the common filter identity and clone operation.

## Syntax

```actionscript
new flash.filters.BitmapFilter()
```

## Result and errors

FlashVM can construct a base object for type checks or cloning. To process pixels, pass a concrete supported effect such as BlurFilter, ColorMatrixFilter or ConvolutionFilter.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Construct and clone an empty base instance in FlashVM. Output shows `true`.

```actionscript
var base = flash.filters.BitmapFilter();
var separate = base.clone();
trace(!!separate);
```

[flash.filters](flash.filters.md) · [flash.filters.BitmapFilter.clone](flash.filters.BitmapFilter.clone.md) · [flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.ColorMatrixFilter](flash.filters.ColorMatrixFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/filter.cpp#L141) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BitmapFilter.html)
