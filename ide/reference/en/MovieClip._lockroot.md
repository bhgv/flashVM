# MovieClip._lockroot

[Русский](../ru/MovieClip._lockroot.md)

Controls the AVM1 root boundary of eligible loaded content. Use it when an external movie expects its absolute references to start inside its own clip.

## Syntax

```actionscript
clip._lockroot:Boolean
```

## Result and errors

Write true to establish the boundary or false to clear it. This changes script root resolution; physical display ancestry and transforms stay in place.

## Availability

Classic Flash Player 7+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `true`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._lockroot = true;
trace(clip._lockroot);
```

[MovieClip](MovieClip.md) · [MovieClip._root](MovieClip._root.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_LOCKROOT.md) · [Implementation](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L83) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_lockroot)
