# flash.display.BitmapData.scroll

[English](../en/flash.display.BitmapData.scroll.md)

Сдвигает пиксели внутри существующих границ bitmap.

## Синтаксис

```actionscript
image.scroll(x:Number, y:Number):Void
```

## Параметры

- `x, y` — Смещения по горизонтали и вертикали в пикселях со знаком. Положительные значения сдвигают вправо и вниз. Дробная часть отбрасывается.

## Результат и ошибки

Без возвращаемого значения при успехе. Пиксели, для которых после сдвига нет источника, сохраняют прежние значения. Смещение не меньше соответствующего размера не выполняет запись. При перекрытии читаются исходные пиксели.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Сдвиньте красный пиксель на столбец вправо. В Output появится `16711680`.

```actionscript
var image = flash.display.BitmapData(3, 1, false, 0);
image.setPixel(0, 0, 16711680);
image.scroll(1, 0);
trace(image.getPixel(1, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.fillRect](flash.display.BitmapData.fillRect.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L147) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#scroll%28%29)
