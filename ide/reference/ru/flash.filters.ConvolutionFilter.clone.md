# flash.filters.ConvolutionFilter.clone

[English](../en/flash.filters.ConvolutionFilter.clone.md)

Копирует фильтр в отдельный экземпляр ConvolutionFilter.

## Синтаксис

```actionscript
filter.clone():ConvolutionFilter
```

## Результат и ошибки

Возвращает новое ядро с независимым массивом коэффициентов, копирует размеры и параметры края. Копию можно настроить как отдельный фильтр.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Задайте больший делитель у копии и проверьте оригинал. В Output появится `3`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
var copy = filter.clone();
copy.divisor = 6;
trace(filter.divisor);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#clone%28%29)
