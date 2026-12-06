# flash.display.BitmapData.getColorBoundsRect

[English](../en/flash.display.BitmapData.getColorBoundsRect.md)

Находит минимальный прямоугольник всех совпавших пикселей по битовой маске нужных каналов.

## Синтаксис

```actionscript
image.getColorBoundsRect(mask:Number, color:Number, [findColor:Boolean = true]):Rectangle
```

## Параметры

- `mask` — 32-битная маска для хранимого пикселя ARGB. Например, `0x00FFFFFF` выбирает RGB.
- `color` — 32-битное значение для сравнения с пикселем после маски. FlashVM сравнивает его целиком, поэтому подготовьте число с нужными битами каналов.
- `findColor` — True по умолчанию выбирает равные значения. False выбирает отличающиеся.

## Результат и ошибки

Возвращает новый Rectangle, включающий последний совпавший пиксель целиком. При отсутствии совпадений получается `(0, 0, 0, 0)`. Освобождённый получатель даёт −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Найдите единственный красный пиксель, исключив из сравнения альфа-байт. В Output появится `2`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.setPixel32(2, 1, 255 * 16777216 + 16711680);
var bounds = image.getColorBoundsRect(16777215, 16711680);
trace(bounds.x);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_COLOR_BOUNDS.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L244) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#getColorBoundsRect%28%29)
