# MovieClip.beginFill

[Русский](../ru/MovieClip.beginFill.md)

Choose a solid fill for subsequent paths. Use it before drawing a closed region or a series of filled contours.

## Syntax

```actionscript
clip.beginFill(rgb:Number, [alpha:Number = 100]):Void
```

## Parameters

- `rgb` — Packed RGB color, written as `0xRRGGBB`.
- `alpha` — Optional opacity, clamped to 0–100 percent, default 100.

## Result and errors

Returns no value. Replaces the current fill style; completed paths keep their earlier paint. Call `endFill` when the shape is complete.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Draw a blue rectangle and inspect its right edge. Output shows `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.endFill](MovieClip.endFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.beginBitmapFill](MovieClip.beginBitmapFill.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_styles.inc#L8) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#beginFill%28%29)
