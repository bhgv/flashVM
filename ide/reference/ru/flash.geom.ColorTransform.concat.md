# flash.geom.ColorTransform.concat

[English](../en/flash.geom.ColorTransform.concat.md)

Применяет переданное преобразование, затем текущее и записывает их композицию в текущий объект. Для канала новый множитель равен a.multiplier × b.multiplier, а смещение a.offset + a.multiplier × b.offset, где a — текущий объект.

## Синтаксис

```actionscript
concat(second:ColorTransform):Void
```

## Параметры

- `second` — Цветовое преобразование, применяемое к каналу перед текущим.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var color = flash.geom.ColorTransform();
color.redMultiplier = 1 / 2;
var second = flash.geom.ColorTransform();
second.redOffset = 40;
color.concat(second);
trace(color.redOffset); // 20
```

## См. также

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#concat%28%29)
