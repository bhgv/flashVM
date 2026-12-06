# MovieClip.filters

[Русский](../ru/MovieClip.filters.md)

Read or replace the ordered array of raster filters for the clip. The renderer applies the array in order on the clip layer.

## Syntax

```actionscript
clip.filters:Array
```

## Result and errors

Assignments copy supported typed filter parameters; update by assigning the array again. Assign an empty array to remove effects. Filter coverage and memory bounds belong to the renderer.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, make the filter list empty and read it back. Output shows `0`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.filters = [];
var applied = clip.filters;
trace(applied.length);
```

[Types of filters](flash.filters.md) · [MovieClip](MovieClip.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [MovieClip.blendMode](MovieClip.blendMode.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/clip_filters.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#filters)
