# flash.display.BitmapData.loadBitmap

[Русский](../ru/flash.display.BitmapData.loadBitmap.md)

Read an exported bitmap from the current clip's SWF symbol library. The returned pixels can be modified independently.

## Syntax

```actionscript
flash.display.BitmapData.loadBitmap(id:String):BitmapData
```

## Parameters

- `id` — Linkage name of a bitmap exported by the SWF. FlashVM uses the closest active MovieClip receiver to choose the library.

## Result and errors

Returns a new owned BitmapData. Missing exports, non-bitmap symbols and disposed resources yield null. Modifying the returned image leaves the SWF asset and other loads unchanged.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Export a 3-pixel-wide bitmap as `Badge` in the same SWF as this frame script. Output shows `3`. If the library has no such export, the other branch reports it.

```actionscript
var badge = flash.display.BitmapData.loadBitmap("Badge");
if (badge) {
    trace(badge.width);
} else {
    trace("Missing bitmap export");
}
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.decodeImage](flash.display.BitmapData.decodeImage.md) · [flash.display.BitmapData.clone](flash.display.BitmapData.clone.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Provider guide](../../../flashVM/doc/BITMAP_LOAD_RESOURCE.md) · [Implementation](../../../flashVM/src/standard/bitmap.cpp#L195) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#loadBitmap%28%29)
