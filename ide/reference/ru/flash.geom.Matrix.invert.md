# flash.geom.Matrix.invert

[English](../en/flash.geom.Matrix.invert.md)

Заменяет матрицу обратным преобразованием. Используйте невырожденную матрицу с ненулевым определителем `a*d - b*c`.

## Синтаксис

```actionscript
invert():Void
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
m.invert();
trace(m.tx); // -10
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.identity](flash.geom.Matrix.identity.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#invert%28%29)
