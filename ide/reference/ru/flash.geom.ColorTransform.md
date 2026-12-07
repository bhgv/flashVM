# flash.geom.ColorTransform

[English](../en/flash.geom.ColorTransform.md)

Преобразует красный, зелёный, синий и альфа-каналы независимо по формуле канал × множитель + смещение. Без аргументов множители равны 1, а смещения 0. При отрисовке значение ограничивается диапазоном канала.

## Синтаксис

```actionscript
ColorTransform([redMultiplier:Number], [greenMultiplier:Number], [blueMultiplier:Number], [alphaMultiplier:Number], [redOffset:Number], [greenOffset:Number], [blueOffset:Number], [alphaOffset:Number])
```

## Параметры

- `redMultiplier` — Для красного канала задаёт множитель перед прибавлением смещения.
- `greenMultiplier` — Для зелёного канала задаёт множитель перед прибавлением смещения.
- `blueMultiplier` — Для синего канала задаёт множитель перед прибавлением смещения.
- `alphaMultiplier` — Для альфа-канала задаёт множитель перед прибавлением смещения.
- `redOffset` — Для красного канала задаёт смещение, прибавляемое после умножения.
- `greenOffset` — Для зелёного канала задаёт смещение, прибавляемое после умножения.
- `blueOffset` — Для синего канала задаёт смещение, прибавляемое после умножения.
- `alphaOffset` — Для альфа-канала задаёт смещение, прибавляемое после умножения.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.35](../../../flashVM/doc/COLOR_TRANSFORM.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

Компилятор FlashVM принимает вызов фабрики, показанный ниже. В классическом ActionScript используйте `new flash.geom.ColorTransform(...)`.

```actionscript
var color = flash.geom.ColorTransform();
color.alphaMultiplier = 1 / 2;
var clip = _root.createEmptyMovieClip("tinted", 1);
clip.transform.colorTransform = color;
```

## См. также

[flash.geom.ColorTransform.rgb](flash.geom.ColorTransform.rgb.md) · [flash.geom.ColorTransform.concat](flash.geom.ColorTransform.concat.md) · [flash.geom.Transform.colorTransform](flash.geom.Transform.colorTransform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/ColorTransform.html) · [Учебник по ActionScript 2.0](https://open-flash.github.io/mirrors/learning-as2.pdf#page=572)
