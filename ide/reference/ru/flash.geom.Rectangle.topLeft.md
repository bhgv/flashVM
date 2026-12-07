# flash.geom.Rectangle.topLeft

[English](../en/flash.geom.Rectangle.topLeft.md)

Левый верхний угол в виде Point. Присвоение точки сдвигает обе границы с сохранением правого нижнего угла.

## Синтаксис

```actionscript
topLeft:Point
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.topLeft = flash.geom.Point(15, 25);
trace(r.width); // 35
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.bottomRight](flash.geom.Rectangle.bottomRight.md) · [flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#topLeft)
