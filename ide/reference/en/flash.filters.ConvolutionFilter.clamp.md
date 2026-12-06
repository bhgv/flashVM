# flash.filters.ConvolutionFilter.clamp

[Русский](../ru/flash.filters.ConvolutionFilter.clamp.md)

True by default repeats the nearest source edge for taps outside the image. False uses the configured replacement color and alpha.

## Syntax

```actionscript
filter.clamp:Boolean
```

## Result and errors

Set this before applying the filter to control the response at the image boundary.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the setting on a 3 × 1 sampling kernel. Output shows `false`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.clamp = false;
trace(filter.clamp);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.color](flash.filters.ConvolutionFilter.color.md) · [flash.filters.ConvolutionFilter.alpha](flash.filters.ConvolutionFilter.alpha.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#clamp)
