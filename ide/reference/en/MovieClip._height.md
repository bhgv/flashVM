# MovieClip._height

[Русский](../ru/MovieClip._height.md)

Painted vertical extent in parent-space pixels. It includes drawings, loaded images and children, and accounts for the clip's own scale and rotation.

## Syntax

```actionscript
clip._height:Number
```

## Result and errors

An empty clip reads 0. Assign a finite size to resize with native scale rules. Null, undefined and NaN leave the scale unchanged.

## Availability

Classic Flash Player 4+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

On a scratch timeline, create a child and inspect its value in Output. The trace shows `60`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
clip._height = 60;
trace(clip._height);
```

[MovieClip](MovieClip.md) · [MovieClip._width](MovieClip._width.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip._yscale](MovieClip._yscale.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_NAMED_PROPERTIES.md) · [Implementation](../../../flashVM/src/standard/movieclip_sizing.inc#L15) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_height)
