# flash.display.BitmapData.getPixel32

[Русский](../ru/flash.display.BitmapData.getPixel32.md)

Read the ARGB value of a single pixel.

## Syntax

```actionscript
image.getPixel32(x:Number, y:Number):Number
```

## Parameters

- `x, y` — Coordinates in bitmap pixels, with (0, 0) at top left. FlashVM truncates fractional coordinates toward zero.

## Result and errors

Returns a signed 32-bit ARGB number. An alpha byte of 128 or more makes the result negative. Out-of-bounds reads give 0. A disposed buffer gives −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Read an opaque red pixel. Its bit pattern is `0xFFFF0000`. Output shows `-65536`.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
trace(image.getPixel32(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#getPixel32%28%29)
