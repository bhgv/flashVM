# flash.display.BitmapData.decodeImage

[Русский](../ru/flash.display.BitmapData.decodeImage.md)

Decode complete image bytes supplied as Base64 to get a BitmapData with independent RGBA pixels.

## Syntax

```actionscript
flash.display.BitmapData.decodeImage(encoded:String):BitmapData
```

## Parameters

- `encoded` — The standard Base64 body including any trailing padding, without a data URL. Supported signatures are PNG, JPEG and single-frame GIF89a. Compressed bytes are bounded at 196608 and decoded RGBA at 4194304 bytes.

## Result and errors

Returns a new BitmapData, or undefined for invalid/unsupported data or a codec unavailable in this build. Decoding runs synchronously in the caller's context. The VM reports resource errors. File or network reads are the caller's responsibility.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired image-enabled FlashVM.

## Example

Pass a 1 × 1 PNG to a FlashVM player with image codecs. Output shows `1`.

```actionscript
var png = "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR4nGMwSZ/5HwAEOwI0WTmL2wAAAABJRU5ErkJggg==";
var image = flash.display.BitmapData.decodeImage(png);
if (image) {
    trace(image.width);
} else {
    trace("No image");
}
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.loadBitmap](flash.display.BitmapData.loadBitmap.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Provider guide](../../../flashVM/doc/BITMAPDATA_DECODEIMAGE.md) · [Implementation](../../../flashVM/src/standard/bitmap_decode.cpp#L122)
