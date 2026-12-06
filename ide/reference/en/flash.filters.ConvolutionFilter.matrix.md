# flash.filters.ConvolutionFilter.matrix

[Русский](../ru/flash.filters.ConvolutionFilter.matrix.md)

Row-major kernel weights, with up to 225 entries. Missing slots are zero-filled.

## Syntax

```actionscript
filter.matrix:Array
```

## Result and errors

Reading returns an independent snapshot. Assign the updated array itself to change the filter. Short arrays are padded when the dimensions require it.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the setting on a 3 × 1 sampling kernel. Output shows `4`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
var kernel = filter.matrix;
kernel[1] = 4;
filter.matrix = kernel;
var latest = filter.matrix;
trace(latest[1]);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrixX](flash.filters.ConvolutionFilter.matrixX.md) · [flash.filters.ConvolutionFilter.matrixY](flash.filters.ConvolutionFilter.matrixY.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#matrix)
