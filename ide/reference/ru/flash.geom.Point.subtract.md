# flash.geom.Point.subtract

[English](../en/flash.geom.Point.subtract.md)

Поэлементно вычитает координаты переданной точки и возвращает вектор смещения в новом Point.

## Синтаксис

```actionscript
subtract(v:Point):Point
```

## Параметры

- `v` — Вычитаемая точка.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.subtract(flash.geom.Point(1, 1)).x); // 1
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#subtract%28%29)
