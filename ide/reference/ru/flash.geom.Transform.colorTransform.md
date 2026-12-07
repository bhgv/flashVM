# flash.geom.Transform.colorTransform

[English](../en/flash.geom.Transform.colorTransform.md)

Читает копию локального цветового преобразования. Чтобы изменить клип, присвойте ColorTransform.

## Синтаксис

```actionscript
colorTransform:ColorTransform
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.36](../../../flashVM/doc/TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var color = t.colorTransform;
color.alphaMultiplier = 1 / 2;
t.colorTransform = color;
```

## См. также

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.Transform.concatenatedColorTransform](flash.geom.Transform.concatenatedColorTransform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#colorTransform)
