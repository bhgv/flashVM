# flash.geom.Matrix.createBox

[English](../en/flash.geom.Matrix.createBox.md)

Заменяет коэффициенты преобразованием из поворота, масштабирования по осям и заключительного сдвига.

## Синтаксис

```actionscript
createBox(scaleX:Number, scaleY:Number, [rotation:Number], [tx:Number], [ty:Number]):Void
```

## Параметры

- `scaleX` — Множитель по горизонтали.
- `scaleY` — Множитель по вертикали.
- `rotation` — Угол в радианах. При оси Y вниз положительный угол вращает по часовой стрелке. По умолчанию ноль.
- `tx` — Сдвиг по горизонтали в пикселях.
- `ty` — Сдвиг по вертикали в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.createBox(2, 3, 0, 40, 50);
trace(m.a); // 2
trace(m.tx); // 40
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.createGradientBox](flash.geom.Matrix.createGradientBox.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#createBox%28%29)
