# flash.geom.Point.interpolate

[English](../en/flash.geom.Point.interpolate.md)

Вычисляет pt2 + f × (pt1 − pt2) для каждой компоненты и возвращает новый Point. Доли от нуля до единицы дают точку на отрезке.

## Синтаксис

```actionscript
interpolate(pt1:Point, pt2:Point, f:Number):Point
```

## Параметры

- `pt1` — Результат при f = 1.
- `pt2` — Результат при f = 0.
- `f` — Доля пути к pt1.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
var q = flash.geom.Point(10, 3);
trace(flash.geom.Point.interpolate(p, q, 1 / 4).x); // 8
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#interpolate%28%29)
