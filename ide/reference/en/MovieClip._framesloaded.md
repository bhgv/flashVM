# MovieClip._framesloaded

[Русский](../ru/MovieClip._framesloaded.md)

Reads the number of frames in the installed clip timeline. FlashVM publishes imported timelines after loading, so this equals `_totalframes` for the installed content.

## Syntax

```actionscript
clip._framesloaded:Number
```

## Result and errors

Read-only. Use loader events to observe an external request while it is still in progress.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._framesloaded);
```

[MovieClip](MovieClip.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [MovieClip.getBytesLoaded](MovieClip.getBytesLoaded.md) · [MovieClipLoader](../../../flashVM/doc/AVM1_MOVIE_LOADER.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_CONTENT_INFO.md) · [Implementation](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L131) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_framesloaded)
