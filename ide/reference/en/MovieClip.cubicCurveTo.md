# MovieClip.cubicCurveTo

[Русский](../ru/MovieClip.cubicCurveTo.md)

Append a cubic Bézier segment. Two controls let an editor shape the start and end tangents independently.

## Syntax

```actionscript
clip.cubicCurveTo(control1X:Number, control1Y:Number, control2X:Number, control2Y:Number, anchorX:Number, anchorY:Number):Void
```

## Parameters

- `control1X, control1Y` — First control, in local pixels, defining the initial tangent.
- `control2X, control2Y` — Second control, in local pixels, defining the final tangent.
- `anchorX, anchorY` — Endpoint in clip-local pixels.

## Result and errors

Returns no value. The pen moves to the anchor. The new segment retains the active stroke and fill styles.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Begin a 2-pixel stroke at (10, 8). Inspect the right edge of its geometry without stroke padding. Output shows `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(2, 3434393);
clip.moveTo(10, 8);
clip.cubicCurveTo(10, 28, 50, 28, 50, 8);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.curveTo](MovieClip.curveTo.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [Provider guide](../../../flashVM/doc/ROUND_CURVE_BOUNDS.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_commands.inc#L233)
