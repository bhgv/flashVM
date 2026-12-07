# flash.geom.Transform.concatenatedMatrix

[English](../en/flash.geom.Transform.concatenatedMatrix.md)

Читает матрицу перевода из координат клипа в координаты сцены с учётом преобразований родителей. Свойство доступно для чтения.

## Синтаксис

```actionscript
concatenatedMatrix:Matrix
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.36](../../../flashVM/doc/TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var p = flash.geom.Point(0, 0);
trace(t.concatenatedMatrix.transformPoint(p).x);
```

## См. также

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [flash.geom.Transform.matrix](flash.geom.Transform.matrix.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#concatenatedMatrix)
