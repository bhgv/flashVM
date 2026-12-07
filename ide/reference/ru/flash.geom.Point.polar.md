# flash.geom.Point.polar

[English](../en/flash.geom.Point.polar.md)

Создаёт точку на расстоянии len от начала координат под углом к положительной оси X.

## Синтаксис

```actionscript
polar(len:Number, angle:Number):Point
```

## Параметры

- `len` — Расстояние в пикселях.
- `angle` — Угол в радианах.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
trace(flash.geom.Point.polar(10, 0).x); // 10
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#polar%28%29)
