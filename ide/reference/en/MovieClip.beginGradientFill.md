# MovieClip.beginGradientFill

[Русский](../ru/MovieClip.beginGradientFill.md)

Choose a linear or radial fill for paths drawn next.

## Syntax

```actionscript
clip.beginGradientFill(fillType:String, colors:Array, alphas:Array, ratios:Array, matrix:Object, [spreadMethod:String = "pad"], [interpolationMethod:String = "rgb"], [focalPointRatio:Number = 0]):Void
```

## Parameters

- `fillType` — `linear` along the gradient matrix's axis or `radial` from its center or focus.
- `colors` — Array of packed `0xRRGGBB` colors, one per stop. FlashVM supports up to 15 ordered stops.
- `alphas` — Array of stop opacities, 0–100 percent, with the same length as `colors`.
- `ratios` — Array of ordered positions in 0–255, where 0 and 255 are the ends of the ramp. Length must match `colors`.
- `matrix` — Maps gradient coordinates into clip-local pixels. Use a Matrix or a legacy box with `matrixType = "box"` and `x`, `y`, `w`, `h`, `r` in pixels and radians.
- `spreadMethod` — Optional `pad` (default) extends edge colors, `reflect` mirrors the ramp, and `repeat` tiles it.
- `interpolationMethod` — Optional `rgb` (default) interpolates encoded RGB, while `linearRGB` interpolates linear light.
- `focalPointRatio` — Optional radial focal position, zero by default. FlashVM supports finite values strictly between −1 and 1.

## Result and errors

Returns no value. Stops and matrix are copied when the style is selected. Invalid arrays or matrices leave the prior style in place. Unsupported mode selectors raise an error. Call endFill to finish the filled shape.

## Availability

Classic Flash Player 6+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Draw a rectangle with a blue-to-yellow fill. Output shows `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var matrix = [];
matrix.matrixType = "box";
matrix.x = 0;
matrix.y = 0;
matrix.w = 40;
matrix.h = 20;
matrix.r = 0;
clip.beginGradientFill("linear", [3434393, 16760149], [100, 100], [0, 255], matrix);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.lineGradientStyle](MovieClip.lineGradientStyle.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [Focal geometry](../../../flashVM/doc/FOCAL_GRADIENTS.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_GRADIENT_FILL.md) · [Implementation](../../../flashVM/src/standard/gradient_begin.cpp#L511) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#beginGradientFill%28%29)
