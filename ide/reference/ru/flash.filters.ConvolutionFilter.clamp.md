# flash.filters.ConvolutionFilter.clamp

[English](../en/flash.filters.ConvolutionFilter.clamp.md)

True по умолчанию повторяет ближайший край источника при выборке за границами. False использует заданный цвет и альфа-канал замены.

## Синтаксис

```actionscript
filter.clamp:Boolean
```

## Результат и ошибки

Задайте перед применением фильтра, чтобы управлять результатом у края изображения.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `false`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.clamp = false;
trace(filter.clamp);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.color](flash.filters.ConvolutionFilter.color.md) · [flash.filters.ConvolutionFilter.alpha](flash.filters.ConvolutionFilter.alpha.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#clamp)
