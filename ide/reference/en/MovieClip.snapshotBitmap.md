# MovieClip.snapshotBitmap

[Русский](../ru/MovieClip.snapshotBitmap.md)

Capture an independent raster thumbnail of a MovieClip in its own coordinates. It can be attached at an ordinary bitmap depth.

## Syntax

```actionscript
clip.snapshotBitmap(width:Number, height:Number, scaleX:Number, scaleY:Number, translateX:Number, translateY:Number, [deferred:Boolean = false]):BitmapData
```

## Parameters

- `width, height` — Integer raster dimensions, 1–2880 pixels each. The requested rectangle crops the output.
- `scaleX, scaleY` — Finite nonzero scales applied to the clip's local coordinates, where 1 is the original scale.
- `translateX, translateY` — Finite offsets in destination pixels, applied after scaling.
- `deferred` — False by default rasterizes immediately on the owner thread. True captures an independent drawing resource for on-demand rasterization, including in the paired player worker.

## Result and errors

Returns a BitmapData starting from transparent pixels. The clip is captured in local space even if hidden, while descendants keep their transforms and visibility. Changes made later to the original require another capture. Without AGG or Cairo the validated call returns undefined.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Use a raster-enabled player and capture the 40 × 20 drawing at half size. Output shows `20`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var preview = clip.snapshotBitmap(20, 10, 1 / 2, 1 / 2, 0, 0);
trace(preview.width);
```

[MovieClip](MovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [MovieClip.getRect](MovieClip.getRect.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_SNAPSHOT_BITMAP.md) · [Implementation](../../../flashVM/src/standard/movieclip_snapshot.inc)
