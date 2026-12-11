# Graphics.lineStyle

[English](lineStyle.md) · [Сцена AVM2](README.ru.md)

```actionscript
lineStyle(thickness:Number = NaN, color:uint = 0, alpha:Number = 1,
          pixelHinting:Boolean = false, scaleMode:String = "normal",
          caps:String = null, joints:String = null, miterLimit:Number = 3):void
```

Задаёт обводку следующих контуров. FlashVM ограничивает конечную `thickness` диапазоном 0–255 пикселей. Без этого аргумента или при `NaN` обводка выключается. `color` задаёт RGB, `alpha` ограничивается диапазоном 0–1. `pixelHinting` запрашивает выравнивание прямых по пикселям. Для `scaleMode` доступны `normal`, `none`, `horizontal`, `vertical`. Для `caps` доступны `none`, `round`, `square`, для `joints` — `bevel`, `round`, `miter`. Значение `null` для конца или стыка включает `round`. Отношение `miterLimit` ограничивается диапазоном 1–255 и применяется к стыкам `miter`. При неизвестном значении стиль не меняется.

```actionscript
pen.lineStyle(2, 0x660066, 1, false, "normal", "square", "bevel");
```

[Родственный метод](lineTo.ru.md) · [Реализация](../../src/avm2/graphics.cpp)
