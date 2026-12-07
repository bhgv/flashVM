# flash.geom.Rectangle.bottom

[English](../en/flash.geom.Rectangle.bottom.md)

Нижняя граница равна y + height. Присваивание меняет высоту с сохранением y.

## Синтаксис

```actionscript
bottom:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.bottom = 60;
trace(r.height); // 40
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.top](flash.geom.Rectangle.top.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#bottom)
