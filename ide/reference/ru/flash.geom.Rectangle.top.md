# flash.geom.Rectangle.top

[English](../en/flash.geom.Rectangle.top.md)

Верхняя граница. Присваивание сдвигает её, сохраняя нижнюю границу.

## Синтаксис

```actionscript
top:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.top = 25;
trace(r.height); // 25
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.bottom](flash.geom.Rectangle.bottom.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#top)
