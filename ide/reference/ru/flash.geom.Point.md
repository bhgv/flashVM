# flash.geom.Point

[English](../en/flash.geom.Point.md)

Пара координат в пикселях для положения или смещения.

## Синтаксис

```actionscript
Point(x:Number, y:Number)
```

## Параметры

- `x` — Горизонтальная координата, по умолчанию 0.
- `y` — Вертикальная координата, по умолчанию 0.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

Компилятор FlashVM принимает вызов фабрики, показанный ниже. В классическом ActionScript используйте `new flash.geom.Point(...)`.

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.x); // 2
```

## См. также

[flash.geom.Point.offset](flash.geom.Point.offset.md) · [flash.geom.Point.distance](flash.geom.Point.distance.md) · [flash.geom.Point.interpolate](flash.geom.Point.interpolate.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html)
