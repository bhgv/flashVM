# flash.filters.ColorMatrixFilter

[Русский](../ru/flash.filters.ColorMatrixFilter.md)

Compute each output channel from a weighted sum of the input RGBA bytes and a bias. Use a matrix to tint, desaturate, change contrast or remap channels.

## Syntax

```actionscript
new flash.filters.ColorMatrixFilter([matrix:Array])
```

## Parameters

- `matrix` — Four rows of five values in RGBA output order. Each row has four input multipliers and an offset in byte units. Omitting the argument uses identity.

## Result and errors

Returns a filter with private coefficients. All 20 values must be finite and within ±1000000. Application clamps to bytes. Output geometry stays unchanged.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Replace the red output row with a fixed offset of 64. Green and blue stay at zero. Output shows `4194304`.

```actionscript
var image = flash.display.BitmapData(1, 1, false, 16711680);
var point = flash.geom.Point(0, 0);
var filter = flash.filters.ColorMatrixFilter();
var values = filter.matrix;
values[0] = 0;
values[4] = 64;
filter.matrix = values;
image.applyFilter(image, image.rectangle, point, filter);
trace(image.getPixel(0, 0));
```

[flash.filters](flash.filters.md) · [flash.filters.ColorMatrixFilter.matrix](flash.filters.ColorMatrixFilter.matrix.md) · [flash.filters.ColorMatrixFilter.clone](flash.filters.ColorMatrixFilter.clone.md) · [flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/COLOR_MATRIX_FILTER.md) · [Implementation](../../../flashVM/src/standard/filter.cpp#L123) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html)
