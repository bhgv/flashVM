# MovieClip.setMask

[Русский](../ru/MovieClip.setMask.md)

Clip the visible and interactive portion of a MovieClip to the coverage of another clip.

## Syntax

```actionscript
clip.setMask(mask:Object):Void
```

## Parameters

- `mask` — A live clip in the same context or a resolvable path. Pass null to detach it. A vector mask uses its filled geometry.

## Result and errors

Returns no value. The mask is hidden from ordinary drawing; moving it updates coverage. In SWF 8, enable `cacheAsBitmap` on both clips to use the mask's rendered alpha. Invalid links, including cycles, are rejected.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. The mask leaves the left half of the 40-pixel panel visible. Call `clip.setMask(null)` to reveal the full panel. Output shows `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var mask = _root.createEmptyMovieClip("windowShape", 11);
mask.beginFill(0);
mask.moveTo(0, 0);
mask.lineTo(20, 0);
mask.lineTo(20, 20);
mask.lineTo(0, 20);
mask.endFill();
clip.setMask(mask);
trace(clip.hitTest(32, 10, true));
```

[MovieClip](MovieClip.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/movieclip_mask.cpp#L68) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#setMask%28%29)
