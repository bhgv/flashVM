# MovieClip.stopDrag

[Русский](../ru/MovieClip.stopDrag.md)

End the active pointer drag in this FlashVM context.

## Syntax

```actionscript
clip.stopDrag():Void
```

## Result and errors

Returns no value. Any live MovieClip in the context can end that drag. The clip stays at the position reached when dragging stops.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Start and immediately stop a drag. In a real interaction, put the second call in the pointer-release handler. Output shows `Drag ended`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.startDrag(false);
clip.stopDrag();
trace("Drag ended");
```

[MovieClip](MovieClip.md) · [MovieClip.startDrag](MovieClip.startDrag.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DRAG.md) · [Implementation](../../../flashVM/src/standard/movieclip_stop_drag.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#stopDrag%28%29)
