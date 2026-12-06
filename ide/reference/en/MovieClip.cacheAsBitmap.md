# MovieClip.cacheAsBitmap

[Русский](../ru/MovieClip.cacheAsBitmap.md)

Requests a reusable raster layer for a MovieClip. Use it for stable complex artwork or together with a bitmap mask.

## Syntax

```actionscript
clip.cacheAsBitmap:Boolean
```

## Result and errors

The default is false; an active filter also enables caching. The renderer reuses eligible layers within its memory budget and draws other layers normally. Assign the flag to both target and source for an alpha mask.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `true`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.cacheAsBitmap = true;
trace(clip.cacheAsBitmap);
```

[MovieClip](MovieClip.md) · [MovieClip.filters](MovieClip.filters.md) · [MovieClip.setMask](MovieClip.setMask.md) · [MovieClip.snapshotBitmap](MovieClip.snapshotBitmap.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/movieclip_effects.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#cacheAsBitmap)
