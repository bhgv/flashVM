# flash.filters.ConvolutionFilter.divisor

[Русский](../ru/flash.filters.ConvolutionFilter.divisor.md)

Normalization factor applied to the weighted sum. The stored default is 1. A zero divisor is processed as one.

## Syntax

```actionscript
filter.divisor:Number
```

## Result and errors

For a brightness-preserving blur, use the sum of the kernel weights. FlashVM bounds finite values to ±1000000.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the setting on a 3 × 1 sampling kernel. Output shows `6`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.divisor = 6;
trace(filter.divisor);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#divisor)
