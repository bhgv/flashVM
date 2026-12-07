# flash.geom.Matrix.translate

[English](../en/flash.geom.Matrix.translate.md)

Прибавляет смещения к tx и ty. Четыре линейных коэффициента сохраняют свои значения.

## Синтаксис

```actionscript
translate(tx:Number, ty:Number):Void
```

## Параметры

- `tx` — Сдвиг по горизонтали в пикселях.
- `ty` — Сдвиг по вертикали в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var m = flash.geom.Matrix();
m.translate(10, 4);
trace(m.tx); // 10
```

## См. также

[flash.geom.Matrix](flash.geom.Matrix.md) · [flash.geom.Matrix.tx](flash.geom.Matrix.tx.md) · [flash.geom.Matrix.ty](flash.geom.Matrix.ty.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html#translate%28%29)
