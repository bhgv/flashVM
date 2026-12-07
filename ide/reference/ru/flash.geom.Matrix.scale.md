# flash.geom.Matrix.scale

[English](../en/flash.geom.Matrix.scale.md)

Масштабирует выходные координаты по X и Y, включая уже записанный в матрице сдвиг.

## Синтаксис

```actionscript
scale(sx:Number, sy:Number):Void
```

## Параметры

- `sx` — Множитель по горизонтали.
- `sy` — Множитель по вертикали.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
m.scale(2, 3);
trace(m.tx); // 20
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.concat](flash.geom.Matrix.concat.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#scale%28%29)
