# MovieClip.hitTest

[Русский](../ru/MovieClip.hitTest.md)

Test overlap with another clip or test a point. The one-argument form compares bounds; the point form can inspect painted shape geometry.

## Syntax

```actionscript
clip.hitTest(target:Object):Boolean
clip.hitTest(x:Number, y:Number, [shapeFlag:Boolean = false]):Boolean
```

## Parameters

- `target` — Clip reference or a resolvable clip path in a loaded SWF.
- `x, y` — Point in pixels of the receiver's effective root timeline in a loaded SWF. For native objects without a loaded SWF, use world pixels.
- `shapeFlag` — False (default) checks bounds. True checks supported shapes and applicable masks.

## Result and errors

Returns true for a hit and false otherwise, including an unresolved target in the loaded SWF profile. For object overlap use a second clip; for choosing the frontmost child by bounds, use `getChildDepthAtPoint`.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Move the rectangle right by 50 pixels. Output shows `true` for the first point and `false` for the second.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip._x = 50;
trace(clip.hitTest(55, 10, true));
trace(clip.hitTest(25, 10, true));
```

[MovieClip](MovieClip.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip.setMask](MovieClip.setMask.md) · [MovieClip.getChildDepthAtPoint](MovieClip.getChildDepthAtPoint.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_HIT_ROOT_COORDINATES.md) · [Implementation](../../../flashVM/src/standard/movieclip_shape_query.inc#L15) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#hitTest%28%29)
