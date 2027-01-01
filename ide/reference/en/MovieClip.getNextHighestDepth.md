# MovieClip.getNextHighestDepth

[Русский](../ru/MovieClip.getNextHighestDepth.md)

Find a depth above all nonnegative positions used by the direct children of the receiver.

## Syntax

```actionscript
parent.getNextHighestDepth():Number
```

## Result and errors

Returns 0 when there are no nonnegative slots. Static placements count. When depth 1048575 is occupied the result is 1048576; choose a different slot before attempting insertion.

## Availability

Classic Flash Player 7+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Read the result in Output. The trace shows `8`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.createEmptyMovieClip("layer", 7);
trace(clip.getNextHighestDepth());
```

[MovieClip](MovieClip.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L208) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getNextHighestDepth%28%29)
