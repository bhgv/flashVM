# MovieClip.gotoAndPlay

[Русский](../ru/MovieClip.gotoAndPlay.md)

Select a frame of the receiver's timeline and continue playback.

## Syntax

```actionscript
clip.gotoAndPlay(frame:Object):Void
```

## Parameters

- `frame` — A frame label from this timeline or a numeric frame. A string is matched as a label. Numeric values are rounded down and clamped to 1 through `_totalframes`.

## Result and errors

Returns no value. The selected frame can be read immediately. Its display list and actions are handled at timeline entry. An unknown label reports a not-found error in FlashVM.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Use a numbered frame. In an authored movie you can also pass a label defined on that timeline. The trace shows `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.gotoAndPlay(1);
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndStop](MovieClip.gotoAndStop.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip.play](MovieClip.play.md) · [MovieClip.stop](MovieClip.stop.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_TICKS.md) · [Implementation](../../../flashVM/src/standard/movieclip_playhead.inc#L166) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#gotoAndPlay%28%29)
