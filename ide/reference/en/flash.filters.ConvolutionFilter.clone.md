# flash.filters.ConvolutionFilter.clone

[Русский](../ru/flash.filters.ConvolutionFilter.clone.md)

Copy the filter as a separate ConvolutionFilter instance.

## Syntax

```actionscript
filter.clone():ConvolutionFilter
```

## Result and errors

Returns a new kernel object and an independent coefficient array, copying dimension and edge settings. Configure the copy before applying it as a different kernel.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Set a larger normalization factor on the copy, then inspect the original. Output shows `3`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
var copy = filter.clone();
copy.divisor = 6;
trace(filter.divisor);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#clone%28%29)
