# flash.display.BitmapData.getPixel

[Русский](../ru/flash.display.BitmapData.getPixel.md)

Read the RGB value of a single pixel.

## Syntax

```actionscript
image.getPixel(x:Number, y:Number):Number
```

## Parameters

- `x, y` — Coordinates in bitmap pixels, with (0, 0) at top left. FlashVM truncates fractional coordinates toward zero.

## Result and errors

Returns an RGB number between 0 and 16777215 with the alpha omitted. Out-of-bounds reads give 0. A disposed buffer gives −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Read the RGB of an opaque red pixel. Output shows `16711680`.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
trace(image.getPixel(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#getPixel%28%29)
