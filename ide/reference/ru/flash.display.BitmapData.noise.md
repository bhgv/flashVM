# flash.display.BitmapData.noise

[English](../en/flash.display.BitmapData.noise.md)

Заполняет растр детерминированными псевдослучайными значениями. Те же зерно и параметры дают тот же растр.

## Синтаксис

```actionscript
image.noise(randomSeed:Number, [low:Number = 0], [high:Number = 255], [channelOptions:Number = 7], [grayScale:Boolean = false]):Void
```

## Параметры

- `randomSeed` — Зерно преобразуется в знаковое 32-битное число. Каждый вызов инициализирует собственный генератор.
- `low, high` — Включительный диапазон байтов, по умолчанию 0–255. FlashVM берёт младший байт границы и повышает `high` до `low`, если нужно.
- `channelOptions` — Красному каналу соответствует бит 1, зелёному 2, синему 4 и альфа-каналу 8. По умолчанию 7 выбирает RGB. Невыбранные RGB равны 0, альфа равна 255, если она не выбрана для прозрачного растра.
- `grayScale` — True использует общий серый отсчёт для RGB и отдельный отсчёт для выбранной альфы. По умолчанию false.

## Результат и ошибки

Без возвращаемого значения при успехе. Генератор FlashVM хранит состояние независимо от Math.random. Закрытый bitmap даёт −1.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Установите обе границы в 36. Каждый пиксель получит RGB `0x242424`. В Output появится `2368548`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.noise(41, 36, 36, 7, true);
trace(image.getPixel(0, 0));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.perlinNoise](flash.display.BitmapData.perlinNoise.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_NOISE.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L894) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#noise%28%29)
