# MovieClip._focusrect

[Русский](../ru/MovieClip._focusrect.md)

Controls the built-in focus-outline preference. A child can specify its own value or defer to the surrounding focus policy.

## Syntax

```actionscript
clip._focusrect:Boolean
```

## Result and errors

Write true or false. A null value clears a child's override, and reading an inherited setting on a child yields null. The top-level setting defaults to true; legacy SWF 4/5 intrinsic reads expose a number.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._focusrect = false;
trace(clip._focusrect);
```

[MovieClip](MovieClip.md) · [MovieClip.enabled](MovieClip.enabled.md) · [Provider guide](../../../flashVM/doc/AVM1_DISPLAY_PROPERTIES.md) · [Implementation](../../../flashVM/src/standard/movieclip_legacy_options.cpp#L125) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_focusrect)
