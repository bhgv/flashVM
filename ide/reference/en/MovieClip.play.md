# MovieClip.play

[Русский](../ru/MovieClip.play.md)

Resume this timeline from its current frame.

## Syntax

```actionscript
clip.play():Void
```

## Result and errors

Returns no value and turns on playback for subsequent timeline ticks. Playback state belongs to this timeline; nested clips have their own playheads.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. The empty clip has a single frame. Try the same command on a clip with several authored frames to observe timeline movement. The trace shows `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.play();
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndPlay](MovieClip.gotoAndPlay.md) · [MovieClip.gotoAndStop](MovieClip.gotoAndStop.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_TICKS.md) · [Implementation](../../../flashVM/src/standard/movieclip_playhead.inc#L25) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#play%28%29)
