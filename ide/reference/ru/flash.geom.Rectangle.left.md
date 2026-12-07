# flash.geom.Rectangle.left

[English](../en/flash.geom.Rectangle.left.md)

Левая граница. Присваивание сдвигает её, сохраняя правую границу.

## Синтаксис

```actionscript
left:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.left = 15;
trace(r.width); // 35
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.right](flash.geom.Rectangle.right.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#left)
