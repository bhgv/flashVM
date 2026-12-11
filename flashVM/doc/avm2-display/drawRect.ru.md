# Graphics.drawRect

[English](drawRect.md) · [Сцена AVM2](README.ru.md)

```actionscript
drawRect(x:Number, y:Number, width:Number, height:Number):void
```

Добавляет прямоугольник от `(x, y)` со смещениями `width` и `height` в локальных пикселях. Знак размеров задаёт направление. Используются текущие стили.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.drawRect(2, 2, 18, 18);
```

[Родственный метод](drawRoundRect.ru.md) · [Реализация](../../src/avm2/graphics_shapes.cpp)
