# MovieClip.transform

[Русский](../ru/MovieClip.transform.md)

Accesses this clip's affine and color transforms. The wrapper's local matrix can be used to translate, rotate, scale or skew the instance.

## Syntax

```actionscript
clip.transform:Transform
```

## Result and errors

Modify a matrix and assign it to the wrapper to publish the change. Assigning another clip's Transform copies its current local transforms and keeps the receiving clip's parent. See the guide for ownership and validation.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `24`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var tr = clip.transform;
var matrix = tr.matrix;
matrix.tx = 24;
tr.matrix = matrix;
trace(clip._x);
```

[MovieClip](MovieClip.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip._rotation](MovieClip._rotation.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [Provider guide](../../../flashVM/doc/CLIP_COPY_TRANSFORM.md) · [Implementation](../../../flashVM/src/standard/movieclip_transform_entry.inc#L153) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#transform)
