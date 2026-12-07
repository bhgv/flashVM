# flash.geom.Point.equals

[English](../en/flash.geom.Point.equals.md)

Сравнивает обе координаты двух точек.

## Синтаксис

```actionscript
equals(toCompare:Object):Boolean
```

## Параметры

- `toCompare` — Точка для сравнения.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.equals(flash.geom.Point(2, 3))); // true
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#equals%28%29)
