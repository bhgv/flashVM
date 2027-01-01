# MovieClip._parent

[Русский](../ru/MovieClip._parent.md)

Reads the enclosing clip used by AVM1 target resolution. It gives the immediate container of a child, even when the stage has several nested levels.

## Syntax

```actionscript
clip._parent:MovieClip
```

## Result and errors

This is a read-only reference. A loaded level root has no parent and yields undefined.

## Availability

Classic Flash Player 5+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `/`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._parent._target);
```

[MovieClip](MovieClip.md) · [MovieClip._root](MovieClip._root.md) · [MovieClip._target](MovieClip._target.md) · [Implementation](../../../flashVM/src/standard/movieclip_display_names.inc#L8) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_parent)
