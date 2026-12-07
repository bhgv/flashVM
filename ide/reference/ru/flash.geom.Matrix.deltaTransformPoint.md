# flash.geom.Matrix.deltaTransformPoint

[English](../en/flash.geom.Matrix.deltaTransformPoint.md)

Преобразует вектор смещения линейной частью матрицы. Возвращает новый Point.

## Синтаксис

```actionscript
deltaTransformPoint(pt:Point):Point
```

## Параметры

- `pt` — Исходная точка с координатами X и Y.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
var p = flash.geom.Point(2, 3);
m.translate(10, 4);
trace(m.deltaTransformPoint(p).x); // 2
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#deltaTransformPoint%28%29)
