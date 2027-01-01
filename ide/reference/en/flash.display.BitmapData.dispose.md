# flash.display.BitmapData.dispose

[Русский](../ru/flash.display.BitmapData.dispose.md)

Release the bitmap's native pixel buffer early. Script variables can still hold the discarded bitmap object.

## Syntax

```actionscript
image.dispose():Void
```

## Result and errors

The first call returns no value. Later property reads and many pixel operations return −1. Display objects using this buffer lose the pixels when it is disposed. Independent clones keep their pixels.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Release the buffer and then read its width. Output shows `-1`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.dispose();
trace(image.width);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.clone](flash.display.BitmapData.clone.md) · [flash.display.BitmapData.width](flash.display.BitmapData.width.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Provider guide](../../../flashVM/doc/BITMAP_DATA.md) · [Implementation](../../../flashVM/src/standard/bitmap_dispatch.inc#L32) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#dispose%28%29)
