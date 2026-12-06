# flash.filters.DisplacementMapFilter.clone

[English](../en/flash.filters.DisplacementMapFilter.clone.md)

Копирует фильтр в отдельный экземпляр DisplacementMapFilter.

## Синтаксис

```actionscript
filter.clone():DisplacementMapFilter
```

## Результат и ошибки

Возвращает независимые параметры и копию начала карты. Оба фильтра сохраняют ссылку на тот же BitmapData. Если пиксели должны различаться, отдельно скопируйте карту.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените масштаб копии и проверьте оригинал. В Output появится `4`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var copy = filter.clone();
copy.scaleX = 2;
trace(filter.scaleX);
```

[flash.filters.DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L272) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html#clone%28%29)
