# MovieClip._totalframes

[Русский](../ru/MovieClip._totalframes.md)

Reads the clip timeline's frame count. A new empty clip has one frame.

## Syntax

```actionscript
clip._totalframes:Number
```

## Result and errors

Read-only. The count belongs to this timeline; a child clip can have a different count from its parent.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._totalframes);
```

[MovieClip](MovieClip.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip._framesloaded](MovieClip._framesloaded.md) · [Implementation](../../../flashVM/src/standard/movieclip_display_names.inc#L77) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_totalframes)
