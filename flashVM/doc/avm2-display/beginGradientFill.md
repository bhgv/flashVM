# Graphics.beginGradientFill

[Русский](beginGradientFill.ru.md) · [AVM2 display](README.md)

```actionscript
beginGradientFill(type:String, colors:Array, alphas:Array, ratios:Array,
                  matrix:Matrix = null, spreadMethod:String = "pad",
                  interpolationMethod:String = "rgb", focalPointRatio:Number = 0):void
```

Select a gradient fill for subsequent paths until the next fill style, [endFill](endFill.md) or [clear](clear.md). Colors, positions and matrix are copied at the call. Existing paths retain their styles.

- `type` accepts `GradientType.LINEAR` or `GradientType.RADIAL`.
- `colors` holds 1–15 RGB values in their low 24 bits. The `alphas` and `ratios` arrays must have the same length. Finite opacity values clamp to 0–1. Positions from 0 to 255 are rounded down and must be nondecreasing. Equal positions make a hard transition.
- `matrix` maps gradient coordinates to local pixels. FlashVM uses the identity matrix for `null`. [createGradientBox](createGradientBox.md) places and sizes the ramp. Coefficients must be finite with magnitude at most 1,000,000. The matrix must be invertible.
- `spreadMethod` accepts `SpreadMethod.PAD` to extend endpoint colors, `SpreadMethod.REFLECT` to mirror or `SpreadMethod.REPEAT` to repeat the ramp.
- `interpolationMethod` accepts `InterpolationMethod.RGB` for encoded color interpolation or `InterpolationMethod.LINEAR_RGB` for interpolation in linear light.
- `focalPointRatio` shifts the radial focus. FlashVM accepts strictly interior values between −1 and +1 in this version. Focus applies to radial gradients.

FlashVM raises `ArgumentError` #2004 for invalid ramp values and `TypeError` for incorrect argument types. Installation is synchronous in the interpreter and JIT.

```actionscript
var m:Matrix = new Matrix();
m.createGradientBox(16, 8, 0, 6, 50);
pen.beginGradientFill(GradientType.LINEAR, [0xff0000, 0x0000ff], [1, 1], [0, 255], m);
pen.drawRect(2, 50, 24, 8);
pen.endFill();
```

[Gradient stroke](lineGradientStyle.md) · [Implementation](../../src/avm2/graphics_gradient.cpp)
