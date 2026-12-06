# flash.filters.ConvolutionFilter.matrixY

[Русский](../ru/flash.filters.ConvolutionFilter.matrixY.md)

Vertical kernel dimension, clamped to the integer interval 0–15.

## Syntax

```actionscript
filter.matrixY:Number
```

## Result and errors

Choose the number of kernel rows. FlashVM centers the sampling window at the floor of half the dimension.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the setting on a 3 × 1 sampling kernel. Output shows `2`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.matrixY = 2;
trace(filter.matrixY);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#matrixY)
