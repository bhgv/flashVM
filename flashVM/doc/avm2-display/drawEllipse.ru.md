# Graphics.drawEllipse

[English](drawEllipse.md) · [Сцена AVM2](README.ru.md)

```actionscript
drawEllipse(x:Number, y:Number, width:Number, height:Number):void
```

Добавляет эллипс внутри прямоугольника от `(x, y)` до `(x + width, y + height)`. Все величины заданы в локальных пикселях. Центр совпадает с серединой прямоугольника, полуоси определяются модулями размеров.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.drawEllipse(41, 28, 12, 10);
```

[Родственный метод](drawCircle.ru.md) · [Реализация](../../src/avm2/graphics_shapes.cpp)
