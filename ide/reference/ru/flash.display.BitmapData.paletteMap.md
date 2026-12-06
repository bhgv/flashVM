# flash.display.BitmapData.paletteMap

[English](../en/flash.display.BitmapData.paletteMap.md)

Преобразует пиксели по таблицам, выбирая вклад каждого канала и суммируя их.

## Синтаксис

```actionscript
target.paletteMap(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, [redArray:Array], [greenArray:Array], [blueArray:Array], [alphaArray:Array]):Void
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `redArray, greenArray, blueArray, alphaArray` — Необязательные таблицы из 256 элементов, индекс — байт канала. Каждый элемент даёт целое слово. Пропущенная таблица или null сохраняет вклад исходного канала. Пропущенный элемент переданной таблицы даёт ноль.

## Результат и ошибки

Без возвращаемого значения при успехе. Четыре вклада складываются по модулю 2³². Чтение таблиц и снимка завершается до записи пикселей. Непрозрачный получатель сохраняет альфа 255.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Задайте синий вклад для максимального значения красного канала, заполнив индекс 255. В Output появится `255`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var redTable = [];
redTable[255] = 255;
target.paletteMap(source, source.rectangle, point, redTable);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyChannel](flash.display.BitmapData.copyChannel.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [flash.display.BitmapData.merge](flash.display.BitmapData.merge.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_PALETTE_MAP.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L498) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#paletteMap%28%29)
