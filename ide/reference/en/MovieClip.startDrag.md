# MovieClip.startDrag

[Русский](../ru/MovieClip.startDrag.md)

Make a clip follow the host pointer. The context manages one active drag at a time.

## Syntax

```actionscript
clip.startDrag([lockCenter:Boolean = false], [left:Number], [top:Number], [right:Number], [bottom:Number]):Void
```

## Parameters

- `lockCenter` — True places the clip origin at the pointer; false (default) preserves the initial pointer offset.
- `left, top, right, bottom` — Optional limiting rectangle in parent-local pixels. Pass all four edges together, or omit all four for free movement.

## Result and errors

Returns no value and replaces the previous drag selection. Position updates through host pointer processing. Call `stopDrag` on release or cancellation.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run in a window and move the pointer. The panel follows inside the parent-space rectangle. Invoke `clip.stopDrag()` from the release handler in an interactive movie.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip.startDrag(false, 0, 0, 200, 120);
```

[MovieClip](MovieClip.md) · [MovieClip.stopDrag](MovieClip.stopDrag.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DRAG.md) · [Implementation](../../../flashVM/src/standard/movieclip_start_drag.cpp) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#startDrag%28%29)
