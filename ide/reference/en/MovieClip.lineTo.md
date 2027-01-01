# MovieClip.lineTo

[Русский](../ru/MovieClip.lineTo.md)

Append a straight segment from the current pen position.

## Syntax

```actionscript
clip.lineTo(x:Number, y:Number):Void
```

## Parameters

- `x, y` — Endpoint in clip-local pixels.

## Result and errors

Returns no value and leaves the pen at the endpoint. The segment uses the current stroke and participates in the active filled contour.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Begin a 2-pixel stroke at (10, 8). Inspect the right edge of its geometry without stroke padding. Output shows `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(2, 3434393);
clip.moveTo(10, 8);
clip.lineTo(50, 8);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.moveTo](MovieClip.moveTo.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.curveTo](MovieClip.curveTo.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_commands.inc#L217) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#lineTo%28%29)
