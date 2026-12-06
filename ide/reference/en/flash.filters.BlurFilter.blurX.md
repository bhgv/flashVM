# flash.filters.BlurFilter.blurX

[Русский](../ru/flash.filters.BlurFilter.blurX.md)

Set the horizontal box width for each blur pass, in pixels.

## Syntax

```actionscript
filter.blurX:Number
```

## Result and errors

The default is 4. FlashVM clamps finite values to 0–255. Widths up to 1 leave that axis sharp. Greater widths require additional output margin.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change only the horizontal scale of the blur. Output shows `7`.

```actionscript
var filter = flash.filters.BlurFilter();
filter.blurX = 7;
trace(filter.blurX);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.BlurFilter.blurY](flash.filters.BlurFilter.blurY.md) · [flash.filters.BlurFilter.quality](flash.filters.BlurFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/BLUR_FILTER.md) · [Implementation](../../../flashVM/src/standard/blur.cpp#L18) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#blurX)
