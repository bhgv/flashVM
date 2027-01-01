# MovieClip.toString

[Русский](../ru/MovieClip.toString.md)

Read the clip's dotted display path. It describes the level and the named children used to reach the instance.

## Syntax

```actionscript
clip.toString():String
```

## Result and errors

Returns a string such as `_level0.panel`. The intrinsic path uses names from display state. Use `_target` when a slash path is needed.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Read the result in Output. The trace shows `_level0.panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip.toString());
```

[MovieClip](MovieClip.md) · [MovieClip._target](MovieClip._target.md) · [MovieClip._root](MovieClip._root.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_PATHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_display_names.inc#L185)
