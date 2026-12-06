# MovieClip._quality

[Русский](../ru/MovieClip._quality.md)

The context-wide raster quality policy. The initial setting is `HIGH`. `LOW` uses binary vector coverage; `MEDIUM`, `HIGH` and `BEST` use backend antialiasing in FlashVM.

## Syntax

```actionscript
clip._quality:String
```

## Result and errors

The getter returns an uppercase label. The setter accepts the four labels without ASCII case sensitivity. An unrecognized label leaves the policy unchanged.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `LOW`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var saved = clip._quality;
clip._quality = "low";
trace(clip._quality);
clip._quality = saved;
```

[MovieClip](MovieClip.md) · [MovieClip._highquality](MovieClip._highquality.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Provider guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Implementation](../../../flashVM/src/standard/movieclip_quality.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_quality)
