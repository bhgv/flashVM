# MovieClip.getDepth

[Русский](../ru/MovieClip.getDepth.md)

Read the signed slot number of an instance in its parent's display list. Higher depths paint over lower depths in the same list.

## Syntax

```actionscript
clip.getDepth():Number
```

## Result and errors

Returns the current public depth. Depths are local to the parent; also check `_parent` when comparing two instances.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Read the result in Output. The trace shows `10`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.getDepth());
```

[MovieClip](MovieClip.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.swapDepths](MovieClip.swapDepths.md) · [MovieClip._parent](MovieClip._parent.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L197) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getDepth%28%29)
