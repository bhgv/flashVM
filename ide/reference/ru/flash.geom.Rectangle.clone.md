# flash.geom.Rectangle.clone

[English](../en/flash.geom.Rectangle.clone.md)

Возвращает копию геометрии, которую можно менять отдельно.

## Синтаксис

```actionscript
clone():Rectangle
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var copy = r.clone();
copy.x = 0;
trace(r.x); // 10
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#clone%28%29)
