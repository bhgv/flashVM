# MovieClip.swapDepths

[Русский](../ru/MovieClip.swapDepths.md)

Change painter order among siblings. Move a clip to an unused depth or exchange slots with one already there.

## Syntax

```actionscript
clip.swapDepths(target:Object):Void
```

## Parameters

- `target` — An integer depth in this parent (−16384 through 1048575), or another clip under the same parent.

## Result and errors

Returns no value. The parent and instance names stay in place; both objects report the new depths. A clip under a different parent or an invalid depth raises an argument error.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Create two siblings and swap their painter positions. The trace shows `11`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var upper = _root.createEmptyMovieClip("front", 11);
clip.swapDepths(upper);
trace(clip.getDepth());
```

[MovieClip](MovieClip.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L306) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#swapDepths%28%29)
