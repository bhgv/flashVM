# flash.display.BitmapData.copyChannel

[English](../en/flash.display.BitmapData.copyChannel.md)

Копирует один выбранный канал источника в один канал назначения.

## Синтаксис

```actionscript
target.copyChannel(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, sourceChannel:Number, destChannel:Number):Void
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `sourceChannel, destChannel` — Укажите 1 для красного канала, 2 для зелёного, 4 для синего или 8 для альфа-канала. Для этого метода FlashVM пропускает комбинации флагов.

## Результат и ошибки

Без возвращаемого значения при успехе. При перекрытии порядок обхода сохраняет исходные значения канала. Остальные каналы сохраняются, альфа непрозрачного получателя остаётся 255.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Скопируйте красный канал источника в синий канал назначения в точке (1, 1). В Output появится `255`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
target.copyChannel(source, source.rectangle, point, 1, 4);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.merge](flash.display.BitmapData.merge.md) · [flash.display.BitmapData.setPixel32](flash.display.BitmapData.setPixel32.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_dispatch.inc#L51) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#copyChannel%28%29)
