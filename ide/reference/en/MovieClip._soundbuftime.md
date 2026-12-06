# MovieClip._soundbuftime

[Русский](../ru/MovieClip._soundbuftime.md)

Stores an AVM1 sound-buffer preference shared by clips in the same context. The initial value is 5 seconds.

## Syntax

```actionscript
clip._soundbuftime:Number
```

## Result and errors

The per-context property is stored in signed whole seconds. A playback host controls its actual buffering separately. Null, undefined and NaN assignments leave the value unchanged.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `3`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var saved = clip._soundbuftime;
clip._soundbuftime = 3;
trace(clip._soundbuftime);
clip._soundbuftime = saved;
```

[MovieClip](MovieClip.md) · [MovieClip._quality](MovieClip._quality.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_PROPERTIES.md) · [Implementation](../../../flashVM/src/standard/movieclip_legacy_options.cpp#L181) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_soundbuftime)
