# flash.filters.ConvolutionFilter.bias

[Русский](../ru/flash.filters.ConvolutionFilter.bias.md)

Offset in channel byte units, added after division. The default is 0.

## Syntax

```actionscript
filter.bias:Number
```

## Result and errors

Use a positive bias to brighten channel values after convolution. The renderer clamps the final channels to 0–255.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change the setting on a 3 × 1 sampling kernel. Output shows `32`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.bias = 32;
trace(filter.bias);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L12) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#bias)
