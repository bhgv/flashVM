# flash.filters.DisplacementMapFilter.mode

[English](../en/flash.filters.DisplacementMapFilter.mode.md)

Режим выборки за источником. `wrap` переносит на противоположный край, `clamp` берёт ближний край, `ignore` сохраняет исходный пиксель, `color` подставляет цвет.

## Синтаксис

```actionscript
filter.mode:String
```

## Результат и ошибки

По умолчанию `wrap`. Неизвестное имя во FlashVM тоже выбирает wrap.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте фильтр с небольшой картой и прочитайте изменённый параметр. В Output появится `clamp`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
filter.mode = "clamp";
trace(filter.mode);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mapPoint](flash.filters.DisplacementMapFilter.mapPoint.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#mode)
