# flash.geom.Rectangle.containsPoint

[English](../en/flash.geom.Rectangle.containsPoint.md)

Проверяет Point по тем же границам, что и contains.

## Синтаксис

```actionscript
containsPoint(pt:Point):Boolean
```

## Параметры

- `pt` — Точка в той же системе координат, что и прямоугольник.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.containsPoint(flash.geom.Point(15, 25))); // true
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.contains](flash.geom.Rectangle.contains.md) · [flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#containsPoint%28%29)
