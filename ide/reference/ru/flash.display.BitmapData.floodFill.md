# flash.display.BitmapData.floodFill

[English](../en/flash.display.BitmapData.floodFill.md)

Заменяет связную по четырём сторонам область пикселей, точно совпадающих с исходной точкой по ARGB.

## Синтаксис

```actionscript
image.floodFill(x:Number, y:Number, color:Number):Void
```

## Параметры

- `x, y` — Координаты в пикселях bitmap, начало (0, 0) в левом верхнем углу. FlashVM усекает дробную часть к нулю.
- `color` — Цвет `0xAARRGGBB` как 32-битное слово. Непрозрачный bitmap хранит альфа-канал 255.

## Результат и ошибки

Без возвращаемого значения при успехе. Диагональные пиксели соединяются только через общую цепочку сторон. Исходная точка за пределами пропускается. Заливка готовится до замены, поэтому ошибка выделения ресурсов сохраняет исходное изображение.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Красный разделитель не пропускает заливку к правому пикселю. В Output появятся `255` и `0`.

```actionscript
var image = flash.display.BitmapData(3, 1, false, 0);
image.setPixel(1, 0, 16711680);
image.floodFill(0, 0, 255);
trace(image.getPixel(0, 0));
trace(image.getPixel(2, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.fillRect](flash.display.BitmapData.fillRect.md) · [flash.display.BitmapData.getPixel](flash.display.BitmapData.getPixel.md) · [flash.display.BitmapData.getColorBoundsRect](flash.display.BitmapData.getColorBoundsRect.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_FLOOD_FILL.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L135) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#floodFill%28%29)
