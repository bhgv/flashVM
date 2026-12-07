# flash.geom.Point.add

[English](../en/flash.geom.Point.add.md)

Складывает соответствующие координаты и возвращает новый Point.

## Синтаксис

```actionscript
add(v:Point):Point
```

## Параметры

- `v` — Точка или вектор смещения для сложения.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
var q = flash.geom.Point(4, 5);
trace(p.add(q).x); // 6
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#add%28%29)
