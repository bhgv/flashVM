# flash.filters.BlurFilter.blurY

[Русский](../ru/flash.filters.BlurFilter.blurY.md)

Set the vertical box width for each blur pass, in pixels.

## Syntax

```actionscript
filter.blurY:Number
```

## Result and errors

The default is 4. FlashVM clamps finite values to 0–255. Widths up to 1 leave that axis sharp. Greater widths require additional output margin.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. Use a typed instance with bitmap or display-layer filters.

## Example

Change only the vertical scale of the blur. Output shows `9`.

```actionscript
var filter = flash.filters.BlurFilter();
filter.blurY = 9;
trace(filter.blurY);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.BlurFilter.blurX](flash.filters.BlurFilter.blurX.md) · [flash.filters.BlurFilter.quality](flash.filters.BlurFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Provider guide](../../../flashVM/doc/BLUR_FILTER.md) · [Implementation](../../../flashVM/src/standard/blur.cpp#L18) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#blurY)
