# MovieClip._xscale

[Русский](../ru/MovieClip._xscale.md)

Scale on the clip's local X axis in percent. It starts at 100.

## Syntax

```actionscript
clip._xscale:Number
```

## Result and errors

Use 50 for half scale and negative percentages for a reflection on this axis. Zero flattens the axis and can make inverse coordinate queries fail.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._xscale = 50;
trace(clip._xscale);
```

[MovieClip](MovieClip.md) · [MovieClip._yscale](MovieClip._yscale.md) · [MovieClip._width](MovieClip._width.md) · [MovieClip.transform](MovieClip.transform.md) · [Implementation](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_xscale)
