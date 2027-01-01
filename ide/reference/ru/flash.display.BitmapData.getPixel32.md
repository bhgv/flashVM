# flash.display.BitmapData.getPixel32

[English](../en/flash.display.BitmapData.getPixel32.md)

Читает значение ARGB одного пикселя.

## Синтаксис

```actionscript
image.getPixel32(x:Number, y:Number):Number
```

## Параметры

- `x, y` — Координаты в пикселях bitmap, начало (0, 0) в левом верхнем углу. FlashVM усекает дробную часть к нулю.

## Результат и ошибки

Возвращает знаковое 32-битное число ARGB. При байте альфа 128 или больше результат отрицательный. Чтение за границами даёт 0. У освобождённого буфера результат −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Прочитайте непрозрачный красный пиксель `0xFFFF0000`. В Output появится `-65536`.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
trace(image.getPixel32(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [flash.display.BitmapData.transparent](flash.display.BitmapData.transparent.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L247) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#getPixel32%28%29)
