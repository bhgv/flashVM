# flash.geom.Matrix.createGradientBox

[English](../en/flash.geom.Matrix.createGradientBox.md)

Строит матрицу вписывания градиента в прямоугольник. Плеер масштабирует внутренний диапазон градиента в 1638,4 единицы до ширины и высоты и помещает начало координат градиента в центр прямоугольника.

## Синтаксис

```actionscript
createGradientBox(width:Number, height:Number, [rotation:Number], [tx:Number], [ty:Number]):Void
```

## Параметры

- `width` — Ширина прямоугольника в пикселях.
- `height` — Высота прямоугольника в пикселях.
- `rotation` — Угол в радианах. При оси Y вниз положительный угол вращает по часовой стрелке. По умолчанию ноль.
- `tx` — Левая граница в пикселях, по умолчанию 0.
- `ty` — Верхняя граница в пикселях, по умолчанию 0.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.createGradientBox(160, 80, 0, 10, 20);
trace(m.tx); // 90
trace(m.ty); // 60
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.createBox](flash.geom.Matrix.createBox.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#createGradientBox%28%29)
