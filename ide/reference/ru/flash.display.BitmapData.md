# flash.display.BitmapData

[English](../en/flash.display.BitmapData.md)

BitmapData хранит растровое изображение для рисования, обработки пикселей и передачи на сцену. Начало координат в левом верхнем углу. Пиксель задаётся четырьмя байтами ARGB. У непрозрачного буфера альфа всегда равна 255.

![Байты пикселя ARGB](../images/bitmap-argb-ru.svg)

## Конструктор

```actionscript
new flash.display.BitmapData(width:Number, height:Number, [transparent:Boolean = true], [fillColor:Number = 0xFFFFFFFF])
```

- `width`, `height` — размеры в пикселях. FlashVM поддерживает размеры от 1 до 2880 пикселей и отбрасывает дробную часть.
- `transparent` — возможность хранить альфа-канал в каждом пикселе. По умолчанию true.
- `fillColor` — начальное слово `0xAARRGGBB`. По умолчанию непрозрачный белый.

Конструктор возвращает буфер с независимым владением. Размеры вне допустимого диапазона дают уже освобождённый bitmap. При преобразовании аргументов или выделении памяти возможна ошибка. [clone](flash.display.BitmapData.clone.md) копирует буфер, [dispose](flash.display.BitmapData.dispose.md) высвобождает пиксели.

## Работа с растром

[Чтение RGB](flash.display.BitmapData.getPixel.md) · [Чтение ARGB](flash.display.BitmapData.getPixel32.md) · [Заливка](flash.display.BitmapData.fillRect.md) · [Копирование](flash.display.BitmapData.copyPixels.md) · [Рисование](flash.display.BitmapData.draw.md) · [Фильтр](flash.display.BitmapData.applyFilter.md) · [Границы фильтра](flash.display.BitmapData.generateFilterRect.md)

## Пример

Создайте прозрачный буфер, залейте прямоугольник с альфа-каналом 128 и прикрепите его к дочернему MovieClip. В Output появится RGB `3434393`. Прикреплённое изображение будет обновляться при правке исходного буфера.

```actionscript
var image = flash.display.BitmapData(40, 24, true, 0);
var swatch = flash.geom.Rectangle(6, 4, 28, 16);
image.fillRect(swatch, 128 * 16777216 + 3434393);
trace(image.getPixel(6, 4));
var clip = _root.createEmptyMovieClip("swatch", 12);
clip.attachBitmap(image, 1);
```

## Доступность

Flash Player 8 и FlashVM AVM1. Примеры используют возможность FlashVM вызывать встроенные фабрики напрямую. Классический ActionScript 2 использует форму конструктора с `new`. Пиксельные операции доступны в автономном и парном FlashVM. Для рисования MovieClip нужен растеризатор, для [decodeImage](flash.display.BitmapData.decodeImage.md) — кодеки изображений.

[Растр на сцене](MovieClip.attachBitmap.md) · [Изображение из SWF](flash.display.BitmapData.loadBitmap.md) · [Фильтры и маски на сцене](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Исходники конструктора](../../../flashVM/src/standard/bitmap.cpp#L99) · [Справочник Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html)
