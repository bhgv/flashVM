# MovieClip._xmouse

[Русский](../ru/MovieClip._xmouse.md)

Reads the horizontal component of the host's current pointer position in clip-local pixels. FlashVM applies the inverse physical transform, including ancestors.

## Syntax

```actionscript
clip._xmouse:Number
```

## Result and errors

Read-only. A singular transform causes an error. Read both axes in the same input callback for a pointer sample.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Play in a window and move the pointer. Output shows the coordinate when the frame code runs.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._xmouse);
```

[MovieClip](MovieClip.md) · [MovieClip._ymouse](MovieClip._ymouse.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [Provider guide](../../../flashVM/doc/CLIP_POINTER.md) · [Implementation](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L88) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_xmouse)
