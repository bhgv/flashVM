# Graphics.lineTo

[English](lineTo.md) · [Сцена AVM2](README.ru.md)

```actionscript
lineTo(x:Number, y:Number):void
```

Добавляет прямой отрезок от пера до локальных пиксельных координат `(x, y)` и переносит туда перо. Вид линии определяется текущей обводкой и заливкой.

Ограничения координат приведены в [описании сцены](README.ru.md).

```actionscript
pen.lineTo(24, 43);
```

[Родственный метод](moveTo.ru.md) · [Реализация](../../src/avm2/graphics.cpp)
