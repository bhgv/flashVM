# flash.filters.DisplacementMapFilter.componentX

[English](../en/flash.filters.DisplacementMapFilter.componentX.md)

Канал карты для горизонтального движения. Красный 1, зелёный 2, синий 4, альфа 8. Ноль выключает ось.

## Синтаксис

```actionscript
filter.componentX:Number
```

## Результат и ошибки

Значение 128 нейтрально для поддерживаемого канала. Используйте вместе с scaleX.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте фильтр с небольшой картой и прочитайте изменённый параметр. В Output появится `2`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
filter.componentX = 2;
trace(filter.componentX);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#componentX)
