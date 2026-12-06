# flash.filters.DisplacementMapFilter.mapBitmap

[English](../en/flash.filters.DisplacementMapFilter.mapBitmap.md)

Живой растр со значениями карты смещения. Фильтр сохраняет ссылку на него.

## Синтаксис

```actionscript
filter.mapBitmap:BitmapData
```

## Результат и ошибки

Запись пикселей может повлиять на следующее применение или снимок сцены. Сохраняйте доступность карты, пока нужен фильтр.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте фильтр с небольшой картой и прочитайте изменённый параметр. В Output появится `2`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var second = flash.display.BitmapData(2, 1, false, 0);
filter.mapBitmap = second;
var saved = filter.mapBitmap;
trace(saved.width);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.clone](flash.filters.DisplacementMapFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L109) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#mapBitmap)
