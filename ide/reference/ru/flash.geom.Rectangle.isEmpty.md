# flash.geom.Rectangle.isEmpty

[English](../en/flash.geom.Rectangle.isEmpty.md)

Возвращает true при нулевой или отрицательной ширине либо высоте.

## Синтаксис

```actionscript
isEmpty():Boolean
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.width = 0;
trace(r.isEmpty()); // true
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.setEmpty](flash.geom.Rectangle.setEmpty.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#isEmpty%28%29)
