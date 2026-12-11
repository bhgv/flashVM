# Graphics.lineGradientStyle

[Русский](lineGradientStyle.ru.md) · [AVM2 display](README.md)

```actionscript
lineGradientStyle(type:String, colors:Array, alphas:Array, ratios:Array,
                  matrix:Matrix = null, spreadMethod:String = "pad",
                  interpolationMethod:String = "rgb", focalPointRatio:Number = 0):void
```

Replace the paint for an enabled stroke and preserve its width, caps and joins. The arguments, limits and errors match [beginGradientFill](beginGradientFill.md). Set the stroke with [lineStyle](lineStyle.md) first. A valid gradient leaves a disabled stroke off. Calling `lineStyle` again selects new stroke paint. Existing paths retain their styles.

```actionscript
pen.lineStyle(4);
pen.lineGradientStyle(GradientType.LINEAR, [0, 0xffffff], [1, 1], [0, 255], m, SpreadMethod.REPEAT);
pen.moveTo(2, 69);
pen.lineTo(26, 69);
```

[Implementation](../../src/avm2/graphics_gradient.cpp)
