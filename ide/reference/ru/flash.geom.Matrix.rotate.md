# flash.geom.Matrix.rotate

[English](../en/flash.geom.Matrix.rotate.md)

Поворачивает результат текущего преобразования вокруг начала координат, в том числе вектор сдвига.

## Синтаксис

```actionscript
rotate(angle:Number):Void
```

## Параметры

- `angle` — Угол в радианах. При оси Y вниз положительный угол вращает по часовой стрелке.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.rotate(Math.PI / 2);
trace(Math.round(m.b)); // 1
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.concat](flash.geom.Matrix.concat.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#rotate%28%29)
