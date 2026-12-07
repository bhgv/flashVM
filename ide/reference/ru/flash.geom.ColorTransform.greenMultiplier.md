# flash.geom.ColorTransform.greenMultiplier

[English](../en/flash.geom.ColorTransform.greenMultiplier.md)

Для зелёного канала задаёт множитель перед прибавлением смещения.

## Синтаксис

```actionscript
greenMultiplier:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var color = flash.geom.ColorTransform();
color.greenMultiplier = 1 / 2;
trace(color.greenMultiplier); // 0.5
```

## См. также

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.ColorTransform.rgb](flash.geom.ColorTransform.rgb.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#greenMultiplier)
