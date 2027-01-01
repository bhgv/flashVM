# flash.display.BitmapData.clone

[English](../en/flash.display.BitmapData.clone.md)

Создаёт независимый растровый объект с теми же размерами, режимом прозрачности и пикселями.

## Синтаксис

```actionscript
image.clone():BitmapData
```

## Результат и ошибки

Запись в копию и её освобождение не меняют оригинал. Освобождённый получатель возвращает −1. Ошибка выделения памяти передаётся вызывающему.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Перекрасьте в синий только пиксель копии. В Output будут `16711680` для красного оригинала и `255` для синей копии.

```actionscript
var image = flash.display.BitmapData(2, 2, false, 16711680);
var copy = image.clone();
copy.setPixel(0, 0, 255);
trace(image.getPixel(0, 0));
trace(copy.getPixel(0, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L22) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#clone%28%29)
