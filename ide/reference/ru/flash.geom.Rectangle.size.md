# flash.geom.Rectangle.size

[English](../en/flash.geom.Rectangle.size.md)

Ширина в x и высота в y объекта Point. Присвоение точки меняет размер при прежнем начале.

## Синтаксис

```actionscript
size:Point
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.size = flash.geom.Point(80, 60);
trace(r.height); // 60
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.width](flash.geom.Rectangle.width.md) · [flash.geom.Rectangle.height](flash.geom.Rectangle.height.md) · [flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#size)
