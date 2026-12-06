# MovieClip.removeMovieClip

[Русский](../ru/MovieClip.removeMovieClip.md)

Detach a MovieClip from its parent's display list and stop its playback. Use this to clean up clips created by a script.

## Syntax

```actionscript
clip.removeMovieClip():Void
```

## Result and errors

Returns no value. The parent's current name/depth bindings are cleared when they refer to this object. Other script references can continue to keep it alive. FlashVM's native method also accepts authored depths; authored timeline actions can subsequently place an instance again.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Read the result in Output. The trace shows `undefined`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.removeMovieClip();
trace(_root.getInstanceAtDepth(10));
```

[MovieClip](MovieClip.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.createEmptyMovieClip](MovieClip.createEmptyMovieClip.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_REMOVAL_ATOMICITY.md) · [Implementation](../../../flashVM/src/standard/movieclip_remove.cpp#L13) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#removeMovieClip%28%29)
