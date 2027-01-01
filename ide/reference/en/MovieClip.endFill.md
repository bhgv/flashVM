# MovieClip.endFill

[Русский](../ru/MovieClip.endFill.md)

Finish the current filled path and clear the active fill style.

## Syntax

```actionscript
clip.endFill():Void
```

## Result and errors

Returns no value. The fill covers the region closed by the last edge back to its starting point. Following paths can still use the current stroke. Old fills remain visible.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Check a point inside the region after finishing the fill. Output shows `true`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
trace(clip.hitTest(10, 10, true));
```

[MovieClip](MovieClip.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.clear](MovieClip.clear.md) · [Implementation](../../../flashVM/src/standard/movieclip_pen_styles.inc#L38) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#endFill%28%29)
