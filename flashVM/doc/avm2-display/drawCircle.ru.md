# Graphics.drawCircle

[English](drawCircle.md) · [Сцена AVM2](README.ru.md)

```actionscript
drawCircle(x:Number, y:Number, radius:Number):void
```

Добавляет окружность с центром `(x, y)` в локальных пикселях. FlashVM использует модуль `radius` в тех же единицах и строит окружность из восьми квадратичных дуг.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.drawCircle(8, 8, 6);
```

[Родственный метод](drawEllipse.ru.md) · [Реализация](../../src/avm2/graphics_shapes.cpp)
