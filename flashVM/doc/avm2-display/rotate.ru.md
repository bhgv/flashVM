# Matrix.rotate

[English](rotate.md) · [Сцена AVM2](README.ru.md)

```actionscript
rotate(angle:Number):void
```

Применяет поворот на `angle` радиан после текущего преобразования. Поворачиваются линейная часть и вектор переноса.

```actionscript
m.rotate(Math.PI / 2);
```

[Связанный метод](createBox.ru.md) · [Реализация](../../src/avm2/matrix.cpp)
