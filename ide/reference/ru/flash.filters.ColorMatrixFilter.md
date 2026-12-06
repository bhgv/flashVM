# flash.filters.ColorMatrixFilter

[English](../en/flash.filters.ColorMatrixFilter.md)

Вычисляет каждый выходной канал как взвешенную сумму входных байтов RGBA со смещением. Матрица позволяет тонировать, обесцвечивать, менять контраст или переставлять каналы.

## Синтаксис

```actionscript
new flash.filters.ColorMatrixFilter([matrix:Array])
```

## Параметры

- `matrix` — Четыре строки по пять значений в порядке выходных каналов RGBA. В каждой четыре входных коэффициента и смещение в байтовых единицах. По умолчанию матрица единичная.

## Результат и ошибки

Возвращает фильтр с собственными коэффициентами. Все 20 чисел должны быть конечными и входить в ±1000000. Результат ограничивается диапазоном байта. Геометрия результата сохраняется.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте постоянное смещение 64 для выходного красного канала. Зелёный и синий остаются нулевыми. В Output появится `4194304`.

```actionscript
var image = flash.display.BitmapData(1, 1, false, 16711680);
var point = flash.geom.Point(0, 0);
var filter = flash.filters.ColorMatrixFilter();
var values = filter.matrix;
values[0] = 0;
values[4] = 64;
filter.matrix = values;
image.applyFilter(image, image.rectangle, point, filter);
trace(image.getPixel(0, 0));
```

[flash.filters](flash.filters.md) · [flash.filters.ColorMatrixFilter.matrix](flash.filters.ColorMatrixFilter.matrix.md) · [flash.filters.ColorMatrixFilter.clone](flash.filters.ColorMatrixFilter.clone.md) · [flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/COLOR_MATRIX_FILTER.md) · [Реализация](../../../flashVM/src/standard/filter.cpp#L123) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ColorMatrixFilter.html)
