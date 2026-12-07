# flash.geom.ColorTransform.blueOffset

[English](../en/flash.geom.ColorTransform.blueOffset.md)

Для синего канала задаёт смещение, прибавляемое после умножения.

## Синтаксис

```actionscript
blueOffset:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var color = flash.geom.ColorTransform();
color.blueOffset = 30;
trace(color.blueOffset); // 30
```

## См. также

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.ColorTransform.rgb](flash.geom.ColorTransform.rgb.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#blueOffset)
