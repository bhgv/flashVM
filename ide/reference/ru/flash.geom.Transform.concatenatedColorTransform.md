# flash.geom.Transform.concatenatedColorTransform

[English](../en/flash.geom.Transform.concatenatedColorTransform.md)

Читает составное цветовое преобразование с учётом родителей. Свойство доступно для чтения.

## Синтаксис

```actionscript
concatenatedColorTransform:ColorTransform
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.36](../../../flashVM/doc/TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
trace(t.concatenatedColorTransform.alphaMultiplier);
```

## См. также

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.ColorTransform](flash.geom.ColorTransform.md) · [flash.geom.Transform.colorTransform](flash.geom.Transform.colorTransform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#concatenatedColorTransform)
