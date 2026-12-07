# flash.geom.Rectangle.union

[English](../en/flash.geom.Rectangle.union.md)

Возвращает новый прямоугольник, охватывающий оба исходных. В него могут попасть точки вне обоих исходных.

## Синтаксис

```actionscript
union(toUnion:Rectangle):Rectangle
```

## Параметры

- `toUnion` — Прямоугольник в той же системе координат.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var other = flash.geom.Rectangle(30, 25, 30, 20);
trace(r.union(other).width); // 50
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.intersection](flash.geom.Rectangle.intersection.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#union%28%29)
