# MovieClip._rotation

[Русский](../ru/MovieClip._rotation.md)

Rotation of the clip about its own origin, in screen degrees. Positive angles turn clockwise in a Y-down coordinate system.

## Syntax

```actionscript
clip._rotation:Number
```

## Result and errors

The initial angle is 0. Fractional degrees are supported. The figure’s saved rotation center becomes its registration point in an exported SWF. Rotation contributes to the local matrix and changes the parent-space bounding rectangle.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `90`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._rotation = 90;
trace(clip._rotation);
```

[MovieClip](MovieClip.md) · [MovieClip.transform](MovieClip.transform.md) · [MovieClip._width](MovieClip._width.md) · [Implementation](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_rotation)
