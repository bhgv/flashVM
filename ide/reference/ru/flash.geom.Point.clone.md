# flash.geom.Point.clone

[English](../en/flash.geom.Point.clone.md)

Возвращает новый Point с теми же координатами.

## Синтаксис

```actionscript
clone():Point
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
trace(p.clone().equals(p)); // true
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#clone%28%29)
