# flash.filters.ConvolutionFilter.color

[English](../en/flash.filters.ConvolutionFilter.color.md)

Цвет `0xRRGGBB` для выборки за границами при clamp = false. По умолчанию чёрный.

## Синтаксис

```actionscript
filter.color:Number
```

## Результат и ошибки

Непрозрачность замены задаётся через alpha. При повторении края цвет замены не используется.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `65280`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.clamp = false;
filter.color = 65280;
trace(filter.color);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#color)
