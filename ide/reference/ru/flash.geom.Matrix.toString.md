# flash.geom.Matrix.toString

[English](../en/flash.geom.Matrix.toString.md)

Возвращает диагностическую строку со значениями шести полей.

## Синтаксис

```actionscript
toString():String
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
trace(m.toString());
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#toString%28%29)
