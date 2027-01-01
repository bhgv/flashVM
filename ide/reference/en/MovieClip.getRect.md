# MovieClip.getRect

[Русский](../ru/MovieClip.getRect.md)

Computes an axis-aligned rectangle in the supplied clip's coordinates. Measures the geometry without expanding it by stroke thickness.

## Syntax

```actionscript
clip.getRect([space:Object]):Object
```

## Parameters

- `space` — The clip defining the coordinate system. FlashVM defaults to the receiver when this value is omitted.

## Result and errors

Returns a new object with `xMin`, `yMin`, `xMax` and `yMax` in pixels. Empty geometry has zero extent. Inverting another clip's singular matrix can fail.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Draw a filled rectangle and calculate its local width from the two X edges. Output shows `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax - box.xMin);
```

[MovieClip](MovieClip.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip._width](MovieClip._width.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Implementation](../../../flashVM/src/standard/movieclip_sizing.inc#L141) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getRect%28%29)
