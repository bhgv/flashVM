# MovieClip.useHandCursor

[Русский](../ru/MovieClip.useHandCursor.md)

Stores the requested hand-cursor preference for an interactive clip. The initial value is true.

## Syntax

```actionscript
clip.useHandCursor:Boolean
```

## Result and errors

FlashVM retains the property on the instance. Cursor presentation depends on the player or embedding frontend.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.useHandCursor = false;
trace(clip.useHandCursor);
```

[MovieClip](MovieClip.md) · [MovieClip.enabled](MovieClip.enabled.md) · [Implementation](../../../flashVM/src/standard/movieclip_factory.inc#L277) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#useHandCursor)
