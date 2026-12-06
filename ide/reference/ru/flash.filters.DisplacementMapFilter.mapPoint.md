# flash.filters.DisplacementMapFilter.mapPoint

[English](../en/flash.filters.DisplacementMapFilter.mapPoint.md)

Координаты левого верхнего пикселя карты относительно источника. По умолчанию (0, 0).

## Синтаксис

```actionscript
filter.mapPoint:Point
```

## Результат и ошибки

При записи координаты копируются. Чтение даёт отдельный Point, поэтому после изменения копии присвойте свойство заново.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте фильтр с небольшой картой и прочитайте изменённый параметр. В Output появится `2`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var point = flash.geom.Point(2, 1);
filter.mapPoint = point;
point.x = 8;
var saved = filter.mapPoint;
trace(saved.x);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#mapPoint)
