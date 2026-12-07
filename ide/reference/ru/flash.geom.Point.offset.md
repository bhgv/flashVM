# flash.geom.Point.offset

[English](../en/flash.geom.Point.offset.md)

Сдвигает точку на заданные величины по горизонтали и вертикали.

## Синтаксис

```actionscript
offset(dx:Number, dy:Number):Void
```

## Параметры

- `dx` — Сдвиг по горизонтали в пикселях.
- `dy` — Сдвиг по вертикали в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
p.offset(4, 0 - 1);
trace(p.x); // 6
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#offset%28%29)
