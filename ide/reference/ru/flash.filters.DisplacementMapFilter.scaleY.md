# flash.filters.DisplacementMapFilter.scaleY

[English](../en/flash.filters.DisplacementMapFilter.scaleY.md)

Вертикальный множитель смещения. При обработке bitmap сдвиг Y выборки равен `(компонент − 128) * scaleY / 256` пикселей.

## Синтаксис

```actionscript
filter.scaleY:Number
```

## Результат и ошибки

По умолчанию 0. FlashVM ограничивает до ±65535. Отрицательный множитель меняет направление выборки.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте фильтр с небольшой картой и прочитайте изменённый параметр. В Output появится `8`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
filter.scaleY = 8;
trace(filter.scaleY);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#scaleY)
