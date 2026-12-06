# flash.display.BitmapData.transparent

[English](../en/flash.display.BitmapData.transparent.md)

Читает может ли растр хранить альфа-канал для каждого пикселя.

## Синтаксис

```actionscript
image.transparent:Boolean
```

## Результат и ошибки

Свойство доступно для чтения. Для освобождённого изображения возвращается −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Создайте растр 4 × 3 с альфа-каналом в каждом пикселе. В Output появится `true`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
trace(image.transparent);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap.cpp#L282) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#transparent)
