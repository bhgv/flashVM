# flash.filters.ColorMatrixFilter.matrix

[English](../en/flash.filters.ColorMatrixFilter.matrix.md)

Читает или задаёт двадцать коэффициентов по строкам. Индексы 4, 9, 14 и 19 — смещения красного, зелёного, синего и альфа-канала результата.

## Синтаксис

```actionscript
filter.matrix:Array
```

## Результат и ошибки

Чтение возвращает новый Array. После изменения присвойте коэффициенты фильтру заново. Фильтр копирует значения после проверки, что все двадцать конечны и находятся в пределах.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените смещение зелёного в копии. В Output появится `0` до присваивания и `24` после.

```actionscript
var filter = flash.filters.ColorMatrixFilter();
var matrix = filter.matrix;
matrix[9] = 24;
var before = filter.matrix;
trace(before[9]);
filter.matrix = matrix;
var after = filter.matrix;
trace(after[9]);
```

[flash.filters.ColorMatrixFilter](flash.filters.ColorMatrixFilter.md) · [flash.filters.ColorMatrixFilter.clone](flash.filters.ColorMatrixFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/COLOR_MATRIX_FILTER.md) · [Реализация](../../../flashVM/src/standard/filter.cpp#L178) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html#matrix)
