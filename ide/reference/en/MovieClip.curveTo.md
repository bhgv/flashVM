# MovieClip.curveTo

[Русский](../ru/MovieClip.curveTo.md)

Append a quadratic Bézier segment from the pen position through the geometry of one control point.

## Syntax

```actionscript
clip.curveTo(controlX:Number, controlY:Number, anchorX:Number, anchorY:Number):Void
```

## Parameters

- `controlX, controlY` — Quadratic control point in clip-local pixels. Pulling it farther from the chord increases the bend.
- `anchorX, anchorY` — Endpoint in clip-local pixels.

## Result and errors

Returns no value. The pen moves to the anchor. The control affects curvature and need not lie on the drawn curve.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Begin a 2-pixel stroke at (10, 8). Inspect the right edge of its geometry without stroke padding. Output shows `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(2, 3434393);
clip.moveTo(10, 8);
clip.curveTo(30, 30, 50, 8);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.moveTo](MovieClip.moveTo.md) · [MovieClip.cubicCurveTo](MovieClip.cubicCurveTo.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_commands.inc#L225) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#curveTo%28%29)
