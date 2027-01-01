# MovieClip.attachBitmap

[Русский](../ru/MovieClip.attachBitmap.md)

Place a live BitmapData in the parent's display list. This is a way to show pixels with the same transforms and painter order as other children.

## Syntax

```actionscript
parent.attachBitmap(bitmap:BitmapData, depth:Number, [pixelSnapping:String = "auto"], [smoothing:Boolean = false]):Void
```

## Parameters

- `bitmap` — A BitmapData value in the clip's context. Pixel edits become visible on the next drawing pass.
- `depth` — Integer child depth in this parent, from −16384 through 1048575 in FlashVM. Use nonnegative depths for dynamically managed artwork.
- `pixelSnapping` — Optional `auto` (default), `always` or `never`. Auto rounds render translation with an identity linear transform; always also works with scale and rotation.
- `smoothing` — Optional flag, false by default. Set true for interpolated bitmap sampling.

## Result and errors

Returns no value. The bitmap depth contributes to bounds and ordering but the static node is anonymous and `getInstanceAtDepth` yields undefined for it. Clearing the parent's script drawing preserves the node. Replace the depth or remove its containing clip to detach it.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. In a raster-enabled FlashVM, snapshot a blue swatch, then attach the bitmap at depth 1. The trace shows `24`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var swatch = _root.createEmptyMovieClip("swatch", 11);
swatch.beginFill(3434393);
swatch.moveTo(0, 0);
swatch.lineTo(24, 0);
swatch.lineTo(24, 16);
swatch.lineTo(0, 16);
swatch.endFill();
var pixels = swatch.snapshotBitmap(24, 16, 1, 1, 0, 0);
swatch.removeMovieClip();
clip.attachBitmap(pixels, 1, "never", true);
trace(clip._width);
```

[MovieClip](MovieClip.md) · [MovieClip.beginBitmapFill](MovieClip.beginBitmapFill.md) · [MovieClip.snapshotBitmap](MovieClip.snapshotBitmap.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_ATTACH_BITMAP.md) · [Implementation](../../../flashVM/src/standard/movieclip_method_bindings.inc#L34) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#attachBitmap%28%29)
