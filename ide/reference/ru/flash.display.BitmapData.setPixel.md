# flash.display.BitmapData.setPixel

[English](../en/flash.display.BitmapData.setPixel.md)

Записывает значение RGB одного пикселя.

## Синтаксис

```actionscript
image.setPixel(x:Number, y:Number, color:Number):Void
```

## Параметры

- `x, y` — Координаты в пикселях bitmap, начало (0, 0) в левом верхнем углу. FlashVM усекает дробную часть к нулю.
- `color` — Цвет RGB `0xRRGGBB`. Операция сохраняет существующий альфа-канал пикселя.

## Результат и ошибки

Без возвращаемого значения при успехе. Точка за пределами пропускается, освобождённый получатель даёт −1. Прежний альфа-канал сохраняется и в прозрачном bitmap.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Запишите синий цвет при альфа-канале 128. Чтение ARGB покажет сохранившуюся прозрачность. В Output появится `-2147483393`.

```actionscript
var image = flash.display.BitmapData(2, 2, true, 128 * 16777216);
image.setPixel(1, 0, 255);
trace(image.getPixel32(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#setPixel%28%29)
