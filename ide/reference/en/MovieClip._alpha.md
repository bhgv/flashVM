# MovieClip._alpha

[Русский](../ru/MovieClip._alpha.md)

Opacity is expressed as a percentage. A clip starts at 100. Its opacity combines with inherited color and opacity when FlashVM renders it.

## Syntax

```actionscript
clip._alpha:Number
```

## Result and errors

Use 0 for transparent artwork and 100 for full opacity. Independent input tests can still find the clip; use visibility or input policy to hide it from picking.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._alpha = 50;
trace(clip._alpha);
```

[MovieClip](MovieClip.md) · [MovieClip._visible](MovieClip._visible.md) · [Implementation](../../../flashVM/src/standard/movieclip_inherited_paint.inc#L31) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_alpha)
