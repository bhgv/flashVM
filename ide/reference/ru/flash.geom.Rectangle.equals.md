# flash.geom.Rectangle.equals

[English](../en/flash.geom.Rectangle.equals.md)

Возвращает true при совпадении x, y, width и height второго Rectangle.

## Синтаксис

```actionscript
equals(toCompare:Object):Boolean
```

## Параметры

- `toCompare` — Прямоугольник в той же системе координат.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.equals(r.clone())); // true
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.clone](flash.geom.Rectangle.clone.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#equals%28%29)
