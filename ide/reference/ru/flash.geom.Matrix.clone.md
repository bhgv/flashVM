# flash.geom.Matrix.clone

[English](../en/flash.geom.Matrix.clone.md)

Возвращает копию всех шести коэффициентов.

## Синтаксис

```actionscript
clone():Matrix
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
var copy = m.clone();
copy.tx = 20;
trace(m.tx); // 0
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#clone%28%29)
