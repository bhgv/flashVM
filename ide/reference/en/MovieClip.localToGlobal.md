# MovieClip.localToGlobal

[Русский](../ru/MovieClip.localToGlobal.md)

Convert a point from clip-local coordinates to stage coordinates. The calculation follows the physical display hierarchy.

## Syntax

```actionscript
clip.localToGlobal(point:Object):Void
```

## Parameters

- `point` — Object with numeric `x` and `y` in clip-local pixels. Pass a Point or another object exposing writable fields.

## Result and errors

Returns no value. The object receives the stage coordinates in place. Ancestor transformations participate in the composition.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Translate the clip by 30 pixels, then convert the supplied point. Output shows `35`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 30;
var point = [];
point.x = 5;
point.y = 6;
clip.localToGlobal(point);
trace(point.x);
```

[MovieClip](MovieClip.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [Provider guide](../../../flashVM/doc/CLIP_POINT_SERVICE.md) · [Implementation](../../../flashVM/src/standard/movieclip_local_global.cpp#L8) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#localToGlobal%28%29)
