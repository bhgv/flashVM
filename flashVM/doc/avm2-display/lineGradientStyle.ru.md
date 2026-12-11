# Graphics.lineGradientStyle

[English](lineGradientStyle.md) · [Сцена AVM2](README.ru.md)

```actionscript
lineGradientStyle(type:String, colors:Array, alphas:Array, ratios:Array,
                  matrix:Matrix = null, spreadMethod:String = "pad",
                  interpolationMethod:String = "rgb", focalPointRatio:Number = 0):void
```

Меняет краску активной обводки, сохраняя её толщину, форму концов и стыков. Аргументы, ограничения и ошибки общие с [beginGradientFill](beginGradientFill.ru.md). Сначала задайте обводку через [lineStyle](lineStyle.ru.md). При выключенной обводке корректный градиент оставляет её выключенной. Следующий вызов `lineStyle` задаёт новый цвет обводки. Ранее нарисованные контуры сохраняют стиль.

```actionscript
pen.lineStyle(4);
pen.lineGradientStyle(GradientType.LINEAR, [0, 0xffffff], [1, 1], [0, 255], m, SpreadMethod.REPEAT);
pen.moveTo(2, 69);
pen.lineTo(26, 69);
```

[Реализация](../../src/avm2/graphics_gradient.cpp)
