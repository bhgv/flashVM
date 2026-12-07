# flash.geom.Matrix.concat

[English](../en/flash.geom.Matrix.concat.md)

Заменяет матрицу композицией. К точке сначала применяется текущая матрица, затем переданная. Порядок важен для сдвигов, поворотов и масштаба.

## Синтаксис

```actionscript
concat(m:Matrix):Void
```

## Параметры

- `m` — Преобразование, применяемое вторым.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 0);
var second = flash.geom.Matrix();
second.scale(2, 2);
m.concat(second);
trace(m.tx); // 20
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#concat%28%29)
