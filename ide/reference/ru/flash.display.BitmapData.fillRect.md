# flash.display.BitmapData.fillRect

[English](../en/flash.display.BitmapData.fillRect.md)

Заливает прямоугольную область одним цветом ARGB. Прямоугольник отсекается по растру.

## Синтаксис

```actionscript
image.fillRect(rect:Rectangle, color:Number):Void
```

## Параметры

- `rect` — Прямоугольник в локальных пикселях. При конечном положительном размере FlashVM округляет начало и конец вниз и отсекает прямоугольник по растру.
- `color` — Цвет `0xAARRGGBB` как 32-битное слово. Непрозрачный bitmap хранит альфа-канал 255.

## Результат и ошибки

Без возвращаемого значения при успехе. Пустое пересечение оставляет растр прежним. Освобождённый bitmap даёт −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Залейте два пикселя в средней строке непрозрачным зелёным. В Output появится `65280`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var rect = flash.geom.Rectangle(1, 1, 2, 1);
image.fillRect(rect, 255 * 16777216 + 65280);
trace(image.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [flash.display.BitmapData.floodFill](flash.display.BitmapData.floodFill.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L189) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#fillRect%28%29)
