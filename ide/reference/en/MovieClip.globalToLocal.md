# MovieClip.globalToLocal

[Русский](../ru/MovieClip.globalToLocal.md)

Convert a stage point to the clip's local coordinates. The calculation follows the physical display hierarchy.

## Syntax

```actionscript
clip.globalToLocal(point:Object):Void
```

## Parameters

- `point` — Object with numeric `x` and `y` in stage pixels. Pass a Point or another object exposing writable fields.

## Result and errors

Returns no value. The object receives the local coordinates in place. Inversion requires a nonsingular transform.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Translate the clip by 30 pixels, then convert the supplied point. Output shows `5`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 30;
var point = [];
point.x = 35;
point.y = 6;
clip.globalToLocal(point);
trace(point.x);
```

[MovieClip](MovieClip.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [Provider guide](../../../flashVM/doc/CLIP_POINT_SERVICE.md) · [Implementation](../../../flashVM/src/standard/movieclip_global_local.cpp#L8) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#globalToLocal%28%29)
