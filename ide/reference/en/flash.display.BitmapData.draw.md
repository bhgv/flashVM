# flash.display.BitmapData.draw

[Русский](../ru/flash.display.BitmapData.draw.md)

Sample a bitmap or rasterize a MovieClip into the destination pixel buffer. Draw can transform, tint and blend that input.

## Syntax

```actionscript
target.draw(source:Object, [matrix:Matrix], [colorTransform:ColorTransform], [blendMode:Object], [clipRect:Rectangle], [smooth:Boolean = false]):Void
```

## Parameters

- `source` — Live BitmapData or MovieClip in the current context. A clip is drawn from its own local content; its descendants keep their transforms and visibility.
- `matrix` — Mapping from source-local coordinates to destination pixels. An omitted or null value uses the identity matrix.
- `colorTransform` — Optional channel factors and offsets. An omitted or null value uses identity color.
- `blendMode` — A supported Flash blend name or integer selector 1–14. The default is `normal`. Alpha and erase use a transparent target.
- `clipRect` — Optional rectangle in destination pixels. The coverage test uses the pixel centers.
- `smooth` — False by default selects nearest bitmap sampling; true uses bilinear sampling. MovieClip bitmap fills keep their own smoothing.

## Result and errors

Returns no value on success. A singular matrix or an empty destination intersection produces no writes. FlashVM prepares the complete source raster before blending, including aliasing draws. Rendering a MovieClip requires a raster backend.

## Availability

Flash Player 8 · FlashVM AVM1, standalone and DisVM-paired. The implementation uses native pixel buffers in the owning FlashVM context.

## Example

Translate the red source by one pixel on both axes with an affine matrix. Output shows `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var move = flash.geom.Matrix(1, 0, 0, 1, 1, 1);
target.draw(source, move);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [MovieClip.snapshotBitmap](MovieClip.snapshotBitmap.md) · [MovieClip.blendMode](MovieClip.blendMode.md) · [Provider guide](../../../flashVM/doc/BITMAP_DRAW.md) · [Implementation](../../../flashVM/src/standard/bitmap_draw.cpp#L266) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#draw%28%29)
