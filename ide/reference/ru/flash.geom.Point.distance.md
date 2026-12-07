# flash.geom.Point.distance

[English](../en/flash.geom.Point.distance.md)

Возвращает расстояние по прямой между двумя точками в пикселях.

## Синтаксис

```actionscript
distance(pt1:Point, pt2:Point):Number
```

## Параметры

- `pt1` — Первая точка.
- `pt2` — Вторая точка.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
var q = flash.geom.Point(5, 7);
trace(flash.geom.Point.distance(p, q)); // 5
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#distance%28%29)
