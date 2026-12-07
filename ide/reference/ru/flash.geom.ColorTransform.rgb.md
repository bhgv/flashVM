# flash.geom.ColorTransform.rgb

[English](../en/flash.geom.ColorTransform.rgb.md)

Читает смещения RGB как упакованный цвет. Присваивание 0xRRGGBB задаёт три смещения RGB и обнуляет их множители, сохраняя оба поля альфа-канала.

## Синтаксис

```actionscript
rgb:Number
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var color = flash.geom.ColorTransform();
color.rgb = 3368601; // 0x336699
trace(color.greenOffset); // 102
```

## См. также

[flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.ColorTransform.redOffset](flash.geom.ColorTransform.redOffset.md) · [flash.geom.ColorTransform.greenOffset](flash.geom.ColorTransform.greenOffset.md) · [flash.geom.ColorTransform.blueOffset](flash.geom.ColorTransform.blueOffset.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html#rgb)
