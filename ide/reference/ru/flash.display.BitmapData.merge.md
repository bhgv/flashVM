# flash.display.BitmapData.merge

[English](../en/flash.display.BitmapData.merge.md)

Смешивает соответствующие каналы RGBA источника и назначения с независимыми целыми весами.

## Синтаксис

```actionscript
target.merge(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, redMult:Number, greenMult:Number, blueMult:Number, alphaMult:Number):Void
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `redMult, greenMult, blueMult, alphaMult` — Конечные веса каналов с усечением и ограничением от 0 до 256. Ноль сохраняет канал назначения, 256 берёт источник, 128 усредняет.

## Результат и ошибки

Без возвращаемого значения при успехе. Взвешенный результат делится на 256 и округляется вниз. Источник и назначение отсекаются согласованно, у непрозрачного результата альфа остаётся 255.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Усредните красный канал источника 255 и назначения 0, чтобы получить красный 127. В Output появится `8323072`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
target.merge(source, source.rectangle, point, 128, 0, 0, 0);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyChannel](flash.display.BitmapData.copyChannel.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.paletteMap](flash.display.BitmapData.paletteMap.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_MERGE.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L429) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#merge%28%29)
