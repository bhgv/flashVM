# MovieClip._yscale

[Русский](../ru/MovieClip._yscale.md)

Scale on the clip's local Y axis in percent. It starts at 100.

## Syntax

```actionscript
clip._yscale:Number
```

## Result and errors

Use 50 for half scale and negative percentages for a reflection on this axis. Zero flattens the axis and can make inverse coordinate queries fail.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._yscale = 50;
trace(clip._yscale);
```

[MovieClip](MovieClip.md) · [MovieClip._xscale](MovieClip._xscale.md) · [MovieClip._height](MovieClip._height.md) · [MovieClip.transform](MovieClip.transform.md) · [Implementation](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_yscale)
