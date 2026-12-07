# flash.geom.Rectangle.containsRectangle

[English](../en/flash.geom.Rectangle.containsRectangle.md)

Проверяет, лежит ли второй прямоугольник целиком внутри текущего. Границы могут совпадать.

## Синтаксис

```actionscript
containsRectangle(rect:Rectangle):Boolean
```

## Параметры

- `rect` — Прямоугольник в той же системе координат.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var other = flash.geom.Rectangle(30, 25, 30, 20);
trace(r.containsRectangle(other)); // false
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.contains](flash.geom.Rectangle.contains.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#containsRectangle%28%29)
