# MovieClip.nextFrame

[Русский](../ru/MovieClip.nextFrame.md)

Select the next frame and pause the receiver.

## Syntax

```actionscript
clip.nextFrame():Void
```

## Result and errors

Returns no value and advances by one frame, limited by the last frame. Playback state belongs to this timeline; nested clips have their own playheads.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. The empty clip has a single frame. Try the same command on a clip with several authored frames to observe timeline movement. The trace shows `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.nextFrame();
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndPlay](MovieClip.gotoAndPlay.md) · [MovieClip.gotoAndStop](MovieClip.gotoAndStop.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_TICKS.md) · [Implementation](../../../flashVM/src/standard/movieclip_playhead.inc#L202) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#nextFrame%28%29)
