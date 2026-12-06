# flash.display.BitmapData.decodeImage

[English](../en/flash.display.BitmapData.decodeImage.md)

Декодирует полное изображение из Base64 и создаёт BitmapData с собственными пикселями RGBA.

## Синтаксис

```actionscript
flash.display.BitmapData.decodeImage(encoded:String):BitmapData
```

## Параметры

- `encoded` — Тело стандартного Base64 с полным завершающим заполнением, если оно нужно, без data URL. Поддерживаются PNG, JPEG и однокадровый GIF89a. Пределы — 196608 сжатых байтов и 4194304 байта RGBA.

## Результат и ошибки

Возвращает новый BitmapData либо undefined для некорректного или неподдерживаемого формата или отсутствующего кодека. Декодирование синхронное в контексте вызывающего. Ошибки выделения ресурсов передаёт VM. Чтение файла или сети выполняет вызывающий.

## Доступность

Расширение AVM1 FlashVM · Автономный и парный FlashVM с кодеками изображений.

## Пример

Передайте PNG 1 × 1 проигрывателю FlashVM с кодеками изображений. В Output появится `1`.

```actionscript
var png = "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR4nGMwSZ/5HwAEOwI0WTmL2wAAAABJRU5ErkJggg==";
var image = flash.display.BitmapData.decodeImage(png);
if (image) {
    trace(image.width);
} else {
    trace("No image");
}
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.loadBitmap](flash.display.BitmapData.loadBitmap.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [Руководство по реализации](../../../flashVM/doc/BITMAPDATA_DECODEIMAGE.ru.md) · [Реализация](../../../flashVM/src/standard/bitmap_decode.cpp#L122)
