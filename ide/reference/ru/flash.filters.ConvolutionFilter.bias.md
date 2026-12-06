# flash.filters.ConvolutionFilter.bias

[English](../en/flash.filters.ConvolutionFilter.bias.md)

Смещение в байтовых единицах после деления. По умолчанию 0.

## Синтаксис

```actionscript
filter.bias:Number
```

## Результат и ошибки

Положительное смещение увеличивает значения каналов после свёртки. Растеризатор ограничивает результат диапазоном 0–255.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `32`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.bias = 32;
trace(filter.bias);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#bias)
