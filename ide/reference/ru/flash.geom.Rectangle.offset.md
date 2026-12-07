# flash.geom.Rectangle.offset

[English](../en/flash.geom.Rectangle.offset.md)

Сдвигает прямоугольник с сохранением размера.

## Синтаксис

```actionscript
offset(dx:Number, dy:Number):Void
```

## Параметры

- `dx` — Величина по горизонтали в пикселях.
- `dy` — Величина по вертикали в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.offset(3, 5);
trace(r.x); // 13
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.offsetPoint](flash.geom.Rectangle.offsetPoint.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#offset%28%29)
