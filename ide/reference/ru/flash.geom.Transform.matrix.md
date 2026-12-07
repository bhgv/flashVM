# flash.geom.Transform.matrix

[English](../en/flash.geom.Transform.matrix.md)

Читает копию локальной матрицы клипа. Чтобы изменить клип, присвойте отредактированную матрицу обратно.

## Синтаксис

```actionscript
matrix:Matrix
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.36](../../../flashVM/doc/TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var m = t.matrix;
m.translate(10, 0);
t.matrix = m;
```

## См. также

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Transform.concatenatedMatrix](flash.geom.Transform.concatenatedMatrix.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#matrix)
