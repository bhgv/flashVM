# Matrix.createBox

[English](createBox.md) · [Сцена AVM2](README.ru.md)

```actionscript
createBox(scaleX:Number, scaleY:Number, rotation:Number = 0,
          tx:Number = 0, ty:Number = 0):void
```

Заменяет матрицу. Сначала поворачивает на `rotation` радиан, затем масштабирует по осям с множителями `scaleX` и `scaleY` и сдвигает на `(tx, ty)` локальных пикселей. Прежние коэффициенты сбрасываются.

```actionscript
m.createBox(2, 3, 0, 5, 7);
```

[Связанный метод](createGradientBox.ru.md) · [Реализация](../../src/avm2/matrix.cpp)
