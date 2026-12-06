# MovieClip.enabled

[Русский](../ru/MovieClip.enabled.md)

Enables automatic input handling on the clip. The default is true. Set false when a visible control should be inactive.

## Syntax

```actionscript
clip.enabled:Boolean
```

## Result and errors

The flag is independent of timeline playback and painting. Use `_visible` to hide the control as well.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.enabled = false;
trace(clip.enabled);
```

[MovieClip](MovieClip.md) · [MovieClip._visible](MovieClip._visible.md) · [Implementation](../../../flashVM/src/standard/movieclip_control_input.cpp#L128) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#enabled)
