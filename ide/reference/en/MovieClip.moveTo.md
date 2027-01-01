# MovieClip.moveTo

[Русский](../ru/MovieClip.moveTo.md)

Move the clip's drawing pen to the start of the next contour.

## Syntax

```actionscript
clip.moveTo(x:Number, y:Number):Void
```

## Parameters

- `x, y` — New pen position in clip-local pixels.

## Result and errors

Returns no value. The move itself adds no painted segment. Use the subsequent line or curve command to draw from the new pen position.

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

[MovieClip](MovieClip.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [MovieClip.curveTo](MovieClip.curveTo.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_commands.inc#L209) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#moveTo%28%29)
