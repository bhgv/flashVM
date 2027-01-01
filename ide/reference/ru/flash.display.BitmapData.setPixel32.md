# flash.display.BitmapData.setPixel32

[English](../en/flash.display.BitmapData.setPixel32.md)

Записывает значение ARGB одного пикселя.

## Синтаксис

```actionscript
image.setPixel32(x:Number, y:Number, color:Number):Void
```

## Параметры

- `x, y` — Координаты в пикселях bitmap, начало (0, 0) в левом верхнем углу. FlashVM усекает дробную часть к нулю.
- `color` — Цвет `0xAARRGGBB` как 32-битное слово. Непрозрачный bitmap хранит альфа-канал 255.

## Результат и ошибки

Без возвращаемого значения при успехе. Точка за пределами пропускается, освобождённый получатель даёт −1. Переданный альфа-канал применяется в прозрачном bitmap.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Запишите синий пиксель с альфа-каналом 64. В Output появится `1073742079`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.setPixel32(1, 0, 64 * 16777216 + 255);
trace(image.getPixel32(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.setPixel](flash.display.BitmapData.setPixel.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#setPixel32%28%29)
