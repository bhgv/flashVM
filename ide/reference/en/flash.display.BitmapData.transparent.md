# flash.display.BitmapData.transparent

[Русский](../ru/flash.display.BitmapData.transparent.md)

Read whether the buffer stores per-pixel alpha.

## Syntax

```actionscript
image.transparent:Boolean
```

## Result and errors

The property is read-only. A disposed image reports −1.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Create a 4 × 3 bitmap with per-pixel alpha. Output shows `true`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
trace(image.transparent);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap.cpp#L282) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#transparent)
