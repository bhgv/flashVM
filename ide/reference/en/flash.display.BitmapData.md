# flash.display.BitmapData

[Русский](../ru/flash.display.BitmapData.md)

BitmapData stores a raster for drawing, pixel processing and display. Its origin is the top-left pixel. A pixel consists of four ARGB bytes. Opaque buffers always use alpha 255.

![ARGB pixel bytes](../images/bitmap-argb-en.svg)

## Constructor

```actionscript
new flash.display.BitmapData(width:Number, height:Number, [transparent:Boolean = true], [fillColor:Number = 0xFFFFFFFF])
```

- `width`, `height` — dimensions in pixels. FlashVM truncates fractional sizes within the supported interval of 1 through 2880 pixels.
- `transparent` — whether each pixel stores its own alpha. Default true.
- `fillColor` — initial `0xAARRGGBB` word. Default opaque white.

Construction returns an independently owned buffer. Numeric dimensions outside the supported range return a disposed bitmap. Argument conversion or allocation can also fail. [clone](flash.display.BitmapData.clone.md) copies the buffer and [dispose](flash.display.BitmapData.dispose.md) releases its pixels.

## Pixel operations

[Read RGB](flash.display.BitmapData.getPixel.md) · [Read ARGB](flash.display.BitmapData.getPixel32.md) · [Fill](flash.display.BitmapData.fillRect.md) · [Copy](flash.display.BitmapData.copyPixels.md) · [Draw](flash.display.BitmapData.draw.md) · [Filter](flash.display.BitmapData.applyFilter.md) · [Filter bounds](flash.display.BitmapData.generateFilterRect.md)

## Example

Create a transparent buffer, fill a rectangle with alpha 128 and attach it to a child clip. Output shows the RGB value `3434393`. Later writes to the source bitmap update the displayed instance.

```actionscript
var image = flash.display.BitmapData(40, 24, true, 0);
var swatch = flash.geom.Rectangle(6, 4, 28, 16);
image.fillRect(swatch, 128 * 16777216 + 3434393);
trace(image.getPixel(6, 4));
var clip = _root.createEmptyMovieClip("swatch", 12);
clip.attachBitmap(image, 1);
```

## Availability

Flash Player 8 and FlashVM AVM1. The examples call the FlashVM native factories directly. The classic ActionScript 2 syntax uses `new`. Pixel operations work in standalone and DisVM-paired FlashVM. Drawing a MovieClip requires raster support, and [decodeImage](flash.display.BitmapData.decodeImage.md) requires image codecs.

[Display a bitmap](MovieClip.attachBitmap.md) · [Load SWF artwork](flash.display.BitmapData.loadBitmap.md) · [Display filters and masks](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Native constructor](../../../flashVM/src/standard/bitmap.cpp#L99) · [Flash AS2 reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html)
