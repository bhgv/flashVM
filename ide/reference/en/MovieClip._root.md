# MovieClip._root

[Русский](../ru/MovieClip._root.md)

Reads the root used for this clip's AVM1 paths. It walks ancestors until it reaches the enclosing level or an active root boundary.

## Syntax

```actionscript
clip._root:MovieClip
```

## Result and errors

The result is a clip reference; _lockroot can affect it for eligible imported content. Use coordinate conversion for the physical stage transform.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `/`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._root._target);
```

[MovieClip](MovieClip.md) · [MovieClip._parent](MovieClip._parent.md) · [MovieClip._lockroot](MovieClip._lockroot.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Implementation](../../../flashVM/src/standard/movieclip_display_names.inc#L29) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/global_props.html#_root)
