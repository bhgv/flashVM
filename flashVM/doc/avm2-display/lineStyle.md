# Graphics.lineStyle

[Русский](lineStyle.ru.md) · [AVM2 display](README.md)

```actionscript
lineStyle(thickness:Number = NaN, color:uint = 0, alpha:Number = 1,
          pixelHinting:Boolean = false, scaleMode:String = "normal",
          caps:String = null, joints:String = null, miterLimit:Number = 3):void
```

Set the stroke for subsequent paths. FlashVM clamps finite `thickness` to 0–255 pixels. Omit it or pass `NaN` to disable strokes. `color` is RGB and `alpha` is clamped to 0–1. `pixelHinting` requests alignment for straight edges. `scaleMode` accepts `normal`, `none`, `horizontal` and `vertical`. For `caps` use `none`, `round` or `square`. For `joints` use `bevel`, `round` or `miter`. Null caps and joints use `round`. The miter ratio is limited to 1–255 and applies to `miter` joins. Unknown selectors are rejected before the new stroke is installed.

```actionscript
pen.lineStyle(2, 0x660066, 1, false, "normal", "square", "bevel");
```

[Related API](lineTo.md) · [Implementation](../../src/avm2/graphics.cpp)
