# flash.display.BitmapData.threshold

[English](../en/flash.display.BitmapData.threshold.md)

Сравнивает пиксели по маске и перекрашивает выбранные точки. Подходит для получения силуэтов и масок замены.

## Синтаксис

```actionscript
target.threshold(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, operation:String, threshold:Number, [color:Number = 0], [mask:Number = 0xFFFFFFFF], [copySource:Boolean = false]):Number
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `operation` — Один из операторов `<`, `<=`, `>`, `>=`, `==`, `!=`. Операнды — беззнаковые 32-битные слова.
- `threshold` — Слово сравнения. Та же маска применяется к пикселю и порогу.
- `color` — Слово ARGB для совпавшего пикселя. По умолчанию 0.
- `mask` — 32-битная маска. По умолчанию включены все биты.
- `copySource` — При true копируются несовпавшие пиксели источника. False сохраняет их прежние значения в назначении.

## Результат и ошибки

Возвращает число совпавших пикселей в допустимой области, включая пиксели уже нужного цвета. Пустая область даёт 0. Снимок источника защищает от перекрытия.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Сравните только RGB и перекрасьте красные пиксели в синий. В Output будут `4` совпадения и новый RGB `255`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var changed = target.threshold(source, source.rectangle, point, "==", 16711680, 255, 16777215);
trace(changed);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getColorBoundsRect](flash.display.BitmapData.getColorBoundsRect.md) · [flash.display.BitmapData.paletteMap](flash.display.BitmapData.paletteMap.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_THRESHOLD.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L320) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#threshold%28%29)
