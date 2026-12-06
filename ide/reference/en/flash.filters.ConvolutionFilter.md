# flash.filters.ConvolutionFilter

[Русский](../ru/flash.filters.ConvolutionFilter.md)

Sample a rectangular neighbourhood of every pixel and combine it with a kernel. The weight pattern can blur, sharpen or detect edges.

## Syntax

```actionscript
new flash.filters.ConvolutionFilter(matrixX:Number, matrixY:Number, matrix:Array, [divisor:Number = 1], [bias:Number = 0], [preserveAlpha:Boolean = true], [clamp:Boolean = true], [color:Number = 0], [alpha:Number = 0])
```

## Parameters

- `matrixX` — Horizontal kernel dimension, clamped to the integer interval 0–15.
- `matrixY` — Vertical kernel dimension, clamped to the integer interval 0–15.
- `matrix` — Row-major kernel weights, with up to 225 entries. Missing slots are zero-filled.
- `divisor` — Normalization factor applied to the weighted sum. The stored default is 1. A zero divisor is processed as one.
- `bias` — Offset in channel byte units, added after division. The default is 0.
- `preserveAlpha` — True by default takes the central source alpha. False also convolves the alpha channel.
- `clamp` — True by default repeats the nearest source edge for taps outside the image. False uses the configured replacement color and alpha.
- `color` — Packed `0xRRGGBB` of the replacement sample when clamp is false. Defaults to black.
- `alpha` — Opacity of the edge replacement color, as a fraction from 0 to 1. The default is 0.

## Result and errors

Returns a typed filter with its own coefficients. A zero-size kernel leaves pixels alone. The result uses the same bounds. Nearby source pixels can influence values at the edge of the copied region.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Average three RGB samples horizontally. A single red value 255 becomes red 85 at the middle pixel. Output shows `5570560`.

```actionscript
var source = flash.display.BitmapData(3, 1, false, 0);
var target = flash.display.BitmapData(3, 1, false, 0);
var point = flash.geom.Point(0, 0);
source.setPixel(1, 0, 16711680);
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
target.applyFilter(source, source.rectangle, point, filter);
trace(target.getPixel(1, 0));
```

[flash.filters](flash.filters.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.divisor](flash.filters.ConvolutionFilter.divisor.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.filters.ConvolutionFilter.clone](flash.filters.ConvolutionFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Provider guide](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Implementation](../../../flashVM/src/standard/convolution.cpp#L390) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html)
