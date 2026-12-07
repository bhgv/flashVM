# flash.geom.Rectangle.contains

[English](../en/flash.geom.Rectangle.contains.md)

Проверяет, попала ли точка в прямоугольник. Левая и верхняя границы входят в область. Правая и нижняя границы исключены.

## Синтаксис

```actionscript
contains(x:Number, y:Number):Boolean
```

## Параметры

- `x` — Координата точки по горизонтали.
- `y` — Координата точки по вертикали.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.contains(10, 20)); // true
trace(r.contains(50, 20)); // false
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.containsPoint](flash.geom.Rectangle.containsPoint.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#contains%28%29)
