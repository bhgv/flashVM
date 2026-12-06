# flash.display.BitmapData.copyPixels

[English](../en/flash.display.BitmapData.copyPixels.md)

Копирует прямоугольный блок пикселей с необязательной маской и альфа-композицией.

## Синтаксис

```actionscript
target.copyPixels(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, [alphaBitmap:BitmapData], [alphaPoint:Point], [mergeAlpha:Boolean = false]):Void
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `alphaBitmap` — Необязательный BitmapData, альфа которого умножает альфа-канал источника. Его область отсекается вместе с остальными буферами.
- `alphaPoint` — Левый верхний пиксель маски, совмещаемый с запрошенной областью. Для маски по умолчанию (0, 0).
- `mergeAlpha` — False заменяет пиксели в прозрачном получателе. True смешивает источник поверх назначения. Непрозрачный получатель смешивает и сохраняет альфа 255.

## Результат и ошибки

Без возвращаемого значения при успехе. Источник и маска читаются из снимков до первой записи, в том числе при перекрытии. Ошибка выделения памяти сохраняет пиксели назначения.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Скопируйте красный источник в более крупный растр в точку (1, 1). В Output появится `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
target.copyPixels(source, source.rectangle, point);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyChannel](flash.display.BitmapData.copyChannel.md) · [flash.display.BitmapData.draw](flash.display.BitmapData.draw.md) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DATA.md) · [Реализация](../../../flashVM/src/standard/bitmap_copy.cpp#L56) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#copyPixels%28%29)
