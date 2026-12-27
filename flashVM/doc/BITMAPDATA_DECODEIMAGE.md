# BitmapData.decodeImage

[Русский](BITMAPDATA_DECODEIMAGE.ru.md) · [Image loading](IMAGE_LOADING.md) · [Implementation](../src/standard/bitmap_decode.cpp)

[Shared C90 Base64 decoder](BINARY_TEXT.md).

```actionscript
var bitmap = flash.display.BitmapData.decodeImage(encoded);
```

`encoded` is a standard base64 string containing a complete PNG, JPEG or
single-frame GIF89a, including any base64 padding. Give the base64 body
directly. Input is limited to 196,608 compressed bytes and 4,194,304 RGBA
bytes. The format is detected by its binary signature.

The method returns a new `BitmapData` with independently owned pixels in
the caller's context. Invalid or unsupported input returns `undefined`.
Exhausting the native decode budget or an allocation failure is reported by
the VM. The call performs
no file or network I/O. It decodes synchronously in its context, so programs
can call it in an ActionScript worker and publish a copied bitmap through a
captured variable. Codecs require the image-enabled FlashVM build profile.

The [SVG image importer](../../ide/as2/desktop-paired-svg-image-task.as) reads
bounded bytes from the mounted workspace and uses this method for validation
and display.

The extension is available to AS2 and AS3. The [AS3 timeline renderer](../../ide/as3/VectorRasters.as3)
caches the decoded bitmap by asset slot and uses it with the placement matrix for the current frame.
