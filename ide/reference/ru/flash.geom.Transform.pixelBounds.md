# flash.geom.Transform.pixelBounds

[English](../en/flash.geom.Transform.pixelBounds.md)

Читает охватывающий прямоугольник клипа в пикселях сцены. FlashVM округляет границы наружу, чтобы целочисленная область охватывала клип. Свойство доступно для чтения.

## Синтаксис

```actionscript
pixelBounds:Rectangle
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.36](../../../flashVM/doc/TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
var bounds = t.pixelBounds;
trace(bounds.width);
```

## См. также

[flash.geom.Transform](flash.geom.Transform.md) · [flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Transform.concatenatedMatrix](flash.geom.Transform.concatenatedMatrix.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html#pixelBounds)
