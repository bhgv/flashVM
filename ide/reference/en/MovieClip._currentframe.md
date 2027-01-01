# MovieClip._currentframe

[Русский](../ru/MovieClip._currentframe.md)

Reads the selected frame number of the clip's own timeline. Frame numbering starts at 1.

## Syntax

```actionscript
clip._currentframe:Number
```

## Result and errors

Read-only. After successful navigation it reflects the selected frame even when its authored actions are pending at the next timeline entry.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.gotoAndStop(1);
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndStop](MovieClip.gotoAndStop.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [Implementation](../../../flashVM/src/standard/movieclip_display_names.inc#L66) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_currentframe)
