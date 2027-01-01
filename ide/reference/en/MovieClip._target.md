# MovieClip._target

[Русский](../ru/MovieClip._target.md)

Read the current slash path within the clip's display level. The root is `/`; the child `panel` at the root has `/panel`.

## Syntax

```actionscript
clip._target:String
```

## Result and errors

Read-only. The path follows instance names; use a live clip reference when moving or comparing objects.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `/panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._target);
```

[MovieClip](MovieClip.md) · [MovieClip._name](MovieClip._name.md) · [MovieClip.toString](MovieClip.toString.md) · [Implementation](../../../flashVM/src/standard/movieclip_display_names.inc#L178) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_target)
