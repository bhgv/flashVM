# flash.display.BitmapData.rectangle

[English](../en/flash.display.BitmapData.rectangle.md)

Читает новый прямоугольник от (0, 0) с размерами растра.

## Синтаксис

```actionscript
image.rectangle:Rectangle
```

## Результат и ошибки

Свойство доступно для чтения. Изменение полученного Rectangle не меняет bitmap. Для освобождённого изображения возвращается −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Создайте растр 4 × 3 с альфа-каналом в каждом пикселе. В Output появится `4`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var bounds = image.rectangle;
trace(bounds.width);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.fillRect](flash.display.BitmapData.fillRect.md) · [flash.display.BitmapData.dispose](flash.display.BitmapData.dispose.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap.cpp#L282) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#rectangle)
