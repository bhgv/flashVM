# flash.display.BitmapData.generateFilterRect

[Русский](../ru/flash.display.BitmapData.generateFilterRect.md)

Calculate the bounds of a filter's output before allocating a target or placing an effect.

## Syntax

```actionscript
image.generateFilterRect(sourceRect:Rectangle, filter:BitmapFilter):Rectangle
```

## Parameters

- `sourceRect` — Source rectangle in bitmap pixels. Supply a Rectangle or numeric x, y, width and height.
- `filter` — The same filter instance used for the planned application. Its blur radii, pass count and shadow placement can affect the bounds.

## Result and errors

Returns a new Rectangle. Blur and shade filters may expand the input rectangle. A color matrix, convolution or displacement preserves it in FlashVM. Disposed receivers give −1. Unsupported filter types fail.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

A 3-pixel blur adds one pixel on each side of a 4-pixel source. Output shows `6`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var blur = flash.filters.BlurFilter(3, 3, 1);
var bounds = image.generateFilterRect(image.rectangle, blur);
trace(bounds.width);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [BlurFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/bitmap_effects.cpp#L334) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#generateFilterRect%28%29)
