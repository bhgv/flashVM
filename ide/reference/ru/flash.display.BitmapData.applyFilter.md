# flash.display.BitmapData.applyFilter

[English](../en/flash.display.BitmapData.applyFilter.md)

Применяет растровый эффект к пикселям источника и записывает результат в получатель. Например, размытие рисует и за границами исходного прямоугольника.

## Синтаксис

```actionscript
target.applyFilter(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, filter:BitmapFilter):Number | undefined
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `filter` — Экземпляр реализованного фильтра. FlashVM поддерживает размытие, цветовую матрицу, свёртку, смещение, свечение, тень, скос и два градиентных эффекта.

## Результат и ошибки

FlashVM возвращает undefined при успехе. Для некоторых недопустимых ресурсов возвращается −1, а эффект тени или скоса на непрозрачном получателе даёт −6. Неподдерживаемые фильтры и ошибки VM передаются вызывающему. Для эффекта с полями используйте `generateFilterRect` и выравнивайте начало исходной области по `destPoint`.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Примените единичную цветовую матрицу. Получатель получит неизменённые красные пиксели в (1, 1). В Output появится `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var color = flash.filters.ColorMatrixFilter();
target.applyFilter(source, source.rectangle, point, color);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [BitmapFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BitmapFilter.html) · [ColorMatrixFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html) · [Фильтры и маски на сцене](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/bitmap_effects.cpp#L236) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#applyFilter%28%29)
