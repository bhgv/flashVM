# Matrix.createGradientBox

[English](createGradientBox.md) · [Сцена AVM2](README.ru.md)

```actionscript
createGradientBox(width:Number, height:Number, rotation:Number = 0,
                  tx:Number = 0, ty:Number = 0):void
```

Заменяет шесть компонентов матрицей области градиента. `width` и `height` в локальных пикселях масштабируют диапазон градиента в 1638,4 пикселя. `rotation` задан в радианах. Перенос равен `(tx + width/2, ty + height/2)`. При нулевом размере матрица вырождена, и методы градиента её отклоняют.

```actionscript
m.createGradientBox(16, 8, 0, 6, 50);
```

[Связанный метод](beginGradientFill.ru.md) · [Реализация](../../src/avm2/matrix.cpp)
