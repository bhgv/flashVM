# flash.geom.Rectangle.inflatePoint

[English](../en/flash.geom.Rectangle.inflatePoint.md)

Раздвигает противоположные границы на одинаковую величину с сохранением центра. Положительные значения расширяют прямоугольник, отрицательные сужают. Величины dx и dy берутся из pt.x и pt.y, как в inflate.

## Синтаксис

```actionscript
inflatePoint(pt:Point):Void
```

## Параметры

- `pt` — Величины со знаком по X и Y в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.inflatePoint(flash.geom.Point(3, 5));
trace(r.width); // 46
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.inflate](flash.geom.Rectangle.inflate.md) · [flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#inflatePoint%28%29)
