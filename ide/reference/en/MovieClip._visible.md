# MovieClip._visible

[Русский](../ru/MovieClip._visible.md)

Controls scene visibility for a clip and its descendants. New clips are visible. A hidden timeline can keep running.

## Syntax

```actionscript
clip._visible:Boolean
```

## Result and errors

Use false to hide the clip or true to show it. A dedicated mask can still supply coverage while hidden.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._visible = false;
trace(clip._visible);
```

[MovieClip](MovieClip.md) · [MovieClip._alpha](MovieClip._alpha.md) · [MovieClip.setMask](MovieClip.setMask.md) · [Implementation](../../../flashVM/src/standard/movieclip_factory.inc#L275) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_visible)
