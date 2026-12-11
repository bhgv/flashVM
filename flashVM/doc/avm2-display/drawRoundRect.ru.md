# Graphics.drawRoundRect

[English](drawRoundRect.md) · [Сцена AVM2](README.ru.md)

```actionscript
drawRoundRect(x:Number, y:Number, width:Number, height:Number,
              ellipseWidth:Number, ellipseHeight:Number = NaN):void
```

Добавляет прямоугольник с противоположными углами `(x, y)` и `(x + width, y + height)` в локальных пикселях. `ellipseWidth` и `ellipseHeight` задают диаметры скругления в пикселях. Опущенная высота или `NaN` подставляет ширину. FlashVM использует модули диаметров и ограничивает их соответствующей стороной. При нулевом диаметре углы прямые.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.drawRoundRect(0, 0, 16, 14, 12);
```

[Родственный метод](drawRect.ru.md) · [Реализация](../../src/avm2/graphics_shapes.cpp)
