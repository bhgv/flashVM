# MovieClip.beginBitmapFill

[Русский](../ru/MovieClip.beginBitmapFill.md)

Fill the next shape with a live BitmapData texture. The pixels are sampled in the texture's coordinates through the supplied mapping.

## Syntax

```actionscript
clip.beginBitmapFill(bitmap:BitmapData, [matrix:Matrix], [repeat:Boolean = true], [smoothing:Boolean = false]):Void
```

## Parameters

- `bitmap` — BitmapData containing the pixels. Later pixel edits affect paths using the same texture.
- `matrix` — Optional affine matrix mapping bitmap pixels to the shape. Identity is used when omitted. The matrix is copied.
- `repeat` — True by default tiles the bitmap. False extends the edge pixels.
- `smoothing` — False by default selects nearest-neighbor sampling. True enables bilinear interpolation.

## Result and errors

Returns no value. A singular or invalid mapping is rejected before changing the current paint. Completed paths retain the texture; clear the clip or detach it to release the geometry using that texture.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. In a raster-enabled FlashVM, capture an 8-pixel bitmap tile and fill a 40-pixel rectangle with it. Output shows `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var swatch = _root.createEmptyMovieClip("swatch", 11);
swatch.beginFill(3434393);
swatch.moveTo(0, 0);
swatch.lineTo(8, 0);
swatch.lineTo(8, 8);
swatch.lineTo(0, 8);
swatch.endFill();
var tile = swatch.snapshotBitmap(8, 8, 1, 1, 0, 0);
swatch.removeMovieClip();
clip.beginBitmapFill(tile);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.endFill](MovieClip.endFill.md) · [MovieClip.clear](MovieClip.clear.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_BITMAP_FILL.md) · [Implementation](../../../flashVM/src/standard/bitmap_fill.cpp#L81) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#beginBitmapFill%28%29)
