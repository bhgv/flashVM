# flash.display.BitmapData.height

[English](../en/flash.display.BitmapData.height.md)

Читает число строк пикселей.

## Синтаксис

```actionscript
image.height:Number
```

## Результат и ошибки

Свойство доступно для чтения. Для освобождённого изображения возвращается −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Создайте растр 4 × 3 с альфа-каналом в каждом пикселе. В Output появится `3`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
trace(image.height);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.width](flash.display.BitmapData.width.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap.cpp#L282) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#height)
