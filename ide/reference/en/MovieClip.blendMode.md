# MovieClip.blendMode

[Русский](../ru/MovieClip.blendMode.md)

Selects how the clip's raster layer combines with the already-painted backdrop. New clips use `normal`.

## Syntax

```actionscript
clip.blendMode:Object
```

## Result and errors

Set a Flash blend name such as `multiply`, or a supported numeric selector. Reading returns the mode name. Layer compositing is performed by the raster renderer.

## Availability

Classic Flash Player 8+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `multiply`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.blendMode = "multiply";
trace(clip.blendMode);
```

[MovieClip](MovieClip.md) · [MovieClip.filters](MovieClip.filters.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Implementation](../../../flashVM/src/standard/movieclip_effects.cpp#L362) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#blendMode)
