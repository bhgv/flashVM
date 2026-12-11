# flash.geom.Matrix

[English](Matrix.md) · [Сцена AVM2](README.ru.md)

```actionscript
new Matrix(a:Number = 1, b:Number = 0, c:Number = 0,
           d:Number = 1, tx:Number = 0, ty:Number = 0)
```

Создаёт независимую матрицу. Все шесть открытых полей имеют тип `Number` и доступны для записи. Матрица переводит `(x, y)` в `(a*x + c*y + tx, b*x + d*y + ty)`. `tx` и `ty` задают смещение в локальных пикселях. Вызов без аргументов создаёт единичную матрицу.

Класс доступен в интерпретаторе и JIT. Значения хранятся в контексте фильма. Неверное число аргументов конструктора или метода вызывает `ArgumentError` № 1063. Операции синхронные.

```actionscript
var m:Matrix = new Matrix();
```

[Связанный метод](createGradientBox.ru.md) · [Реализация](../../src/avm2/matrix.cpp)
