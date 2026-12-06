# flash.filters.ColorMatrixFilter.clone

[English](../en/flash.filters.ColorMatrixFilter.clone.md)

Копирует фильтр в отдельный экземпляр ColorMatrixFilter.

## Синтаксис

```actionscript
filter.clone():ColorMatrixFilter
```

## Результат и ошибки

Возвращает независимый фильтр с теми же коэффициентами. Присваивание массива одному из фильтров меняет только его.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Установите у копии смещение красного 40 и проверьте оригинал. В Output появится `0`.

```actionscript
var base = flash.filters.ColorMatrixFilter();
var copy = base.clone();
var values = copy.matrix;
values[4] = 40;
copy.matrix = values;
var original = base.matrix;
trace(original[4]);
```

[flash.filters.ColorMatrixFilter](flash.filters.ColorMatrixFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Руководство по реализации](../../../flashVM/doc/COLOR_MATRIX_FILTER.md) · [Реализация](../../../flashVM/src/standard/filter.cpp#L153) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html#clone%28%29)
