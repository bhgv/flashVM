# MovieClip._x

[Русский](../ru/MovieClip._x.md)

The horizontal position, in pixels, of the clip origin in its parent's coordinates. A new child starts at 0.

## Syntax

```actionscript
clip._x:Number
```

## Result and errors

Assign a finite pixel coordinate. The translation moves the clip and its descendants.

## Availability

Classic Flash Player 3+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `32`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 32;
trace(clip._x);
```

[MovieClip](MovieClip.md) · [MovieClip._y](MovieClip._y.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip._width](MovieClip._width.md) · [Implementation](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_x)
