# flash.geom.Rectangle.right

[English](../en/flash.geom.Rectangle.right.md)

Правая граница равна x + width. Присваивание меняет ширину с сохранением x.

## Синтаксис

```actionscript
right:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.right = 60;
trace(r.width); // 50
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.left](flash.geom.Rectangle.left.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#right)
