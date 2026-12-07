# flash.geom.Transform

[English](../en/flash.geom.Transform.md)

Даёт доступ к геометрическому и цветовому преобразованиям MovieClip и границам отрисовки. Локальные свойства меняют клип, а составные показывают преобразование с учётом его положения на сцене.

## Синтаксис

```actionscript
Transform(mc:MovieClip)
```

## Параметры

- `mc` — Клип для чтения или изменения преобразований.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.36](../../../flashVM/doc/TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

Компилятор FlashVM принимает вызов фабрики, показанный ниже. В классическом ActionScript используйте `new flash.geom.Transform(...)`.

```actionscript
var clip = _root.createEmptyMovieClip("sample", 1);
var t = flash.geom.Transform(clip);
trace(t.matrix.tx);
```

## См. также

[flash.geom.Transform.matrix](flash.geom.Transform.matrix.md) · [flash.geom.Transform.colorTransform](flash.geom.Transform.colorTransform.md) · [flash.geom.Transform.concatenatedMatrix](flash.geom.Transform.concatenatedMatrix.md) · [flash.geom.Transform.pixelBounds](flash.geom.Transform.pixelBounds.md) · [MovieClip.transform](MovieClip.transform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Transform.html) · [Учебник по ActionScript 2.0](https://open-flash.github.io/mirrors/learning-as2.pdf#page=572)
