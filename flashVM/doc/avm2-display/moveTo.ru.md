# Graphics.moveTo

[English](moveTo.md) · [Сцена AVM2](README.ru.md)

```actionscript
moveTo(x:Number, y:Number):void
```

Переносит перо в локальные пиксельные координаты `(x, y)` и начинает новый подконтур без соединяющего ребра.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.moveTo(6, 43);
```

[Родственный метод](lineTo.ru.md) · [Реализация](../../src/avm2/graphics.cpp)
