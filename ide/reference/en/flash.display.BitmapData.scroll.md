# flash.display.BitmapData.scroll

[Русский](../ru/flash.display.BitmapData.scroll.md)

Shift the pixels within the existing bitmap bounds.

## Syntax

```actionscript
image.scroll(x:Number, y:Number):Void
```

## Parameters

- `x, y` — Signed horizontal and vertical offsets in pixels. Positive offsets move pixels right and down. Fractional offsets truncate toward zero.

## Result and errors

Returns no value on success. Pixels with no source after the shift retain their old values. An offset at least as large as a dimension produces no writes. Overlap uses the original pixels.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Move a red pixel one column to the right. Output shows `16711680`.

```actionscript
var image = flash.display.BitmapData(3, 1, false, 0);
image.setPixel(0, 0, 16711680);
image.scroll(1, 0);
trace(image.getPixel(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.fillRect](flash.display.BitmapData.fillRect.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L147) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#scroll%28%29)
