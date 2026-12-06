# flash.filters.ConvolutionFilter.alpha

[Русский](../ru/flash.filters.ConvolutionFilter.alpha.md)

Opacity of the edge replacement color, as a fraction from 0 to 1. The default is 0.

## Syntax

```actionscript
filter.alpha:Number
```

## Result and errors

It is used for out-of-image taps when clamp is false.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the setting on a 3 × 1 sampling kernel. Output shows `1`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.clamp = false;
filter.alpha = 1;
trace(filter.alpha);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#alpha)
