# flash.geom.Matrix.identity

[English](../en/flash.geom.Matrix.identity.md)

Сбрасывает диагональ до единиц, а остальные коэффициенты до нулей.

## Синтаксис

```actionscript
identity():Void
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
m.identity();
trace(m.tx); // 0
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#identity%28%29)
