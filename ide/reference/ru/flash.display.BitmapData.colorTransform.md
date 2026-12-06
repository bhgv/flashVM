# flash.display.BitmapData.colorTransform

[English](../en/flash.display.BitmapData.colorTransform.md)

Применяет независимые коэффициенты и смещения к каждому каналу RGBA в области.

## Синтаксис

```actionscript
image.colorTransform(rect:Rectangle, colorTransform:ColorTransform):Void
```

## Параметры

- `rect` — Область в пикселях, отсечённая по границам назначения.
- `colorTransform` — Четыре множителя и четыре смещения ColorTransform. Смещения задаются в единицах 8-битного канала, включая альфа.

## Результат и ошибки

Без возвращаемого значения при успехе. Результаты ограничиваются 0–255. Непрозрачный bitmap остаётся непрозрачным. Объект преобразования читается на время вызова и может использоваться снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Добавьте 16 к зелёному каналу, сохранив красный и синий. В Output появится `16715776`.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
var paint = flash.geom.ColorTransform(1, 1, 1, 1, 0, 16, 0, 0);
image.colorTransform(image.rectangle, paint);
trace(image.getPixel(0, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [ColorMatrixFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap.cpp#L462) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#colorTransform%28%29)
