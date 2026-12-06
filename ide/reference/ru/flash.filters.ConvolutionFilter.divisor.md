# flash.filters.ConvolutionFilter.divisor

[English](../en/flash.filters.ConvolutionFilter.divisor.md)

Нормирующий коэффициент взвешенной суммы. По умолчанию 1. При расчёте нуль действует как единица.

## Синтаксис

```actionscript
filter.divisor:Number
```

## Результат и ошибки

Для размытия с сохранением яркости укажите сумму весов. FlashVM допускает конечные значения в пределах ±1000000.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `6`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.divisor = 6;
trace(filter.divisor);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#divisor)
