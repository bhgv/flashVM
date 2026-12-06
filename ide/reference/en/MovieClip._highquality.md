# MovieClip._highquality

[Русский](../ru/MovieClip._highquality.md)

Legacy numeric selector for the quality of the entire FlashVM context.

## Syntax

```actionscript
clip._highquality:Number
```

## Result and errors

The getter maps LOW or MEDIUM to 0, HIGH to 1, and BEST to 2. A write of 0 sets LOW, a value above 1.5 sets BEST, and other nonzero numbers select HIGH. Named writes of null, undefined or NaN preserve the setting.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `BEST`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var saved = clip._quality;
clip._highquality = 2;
trace(clip._quality);
clip._quality = saved;
```

[MovieClip](MovieClip.md) · [MovieClip._quality](MovieClip._quality.md) · [Provider guide](../../../flashVM/doc/STAGE_QUALITY.md) · [Implementation](../../../flashVM/src/standard/movieclip_quality.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_highquality)
