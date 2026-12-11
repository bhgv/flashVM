# Graphics.curveTo

[English](curveTo.md) · [Сцена AVM2](README.ru.md)

```actionscript
curveTo(controlX:Number, controlY:Number, anchorX:Number, anchorY:Number):void
```

Добавляет квадратичную кривую Безье от текущего положения пера. `controlX` и `controlY` задают контрольную точку, `anchorX` и `anchorY` задают конечное положение. Обе пары заданы в локальных пикселях.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.curveTo(15, 43, 24, 43);
```

[Родственный метод](lineTo.ru.md) · [Реализация](../../src/avm2/graphics.cpp)
