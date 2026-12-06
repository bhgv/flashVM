# flash.filters.ConvolutionFilter.alpha

[English](../en/flash.filters.ConvolutionFilter.alpha.md)

Непрозрачность цвета замены у края как доля от 0 до 1. По умолчанию 0.

## Синтаксис

```actionscript
filter.alpha:Number
```

## Результат и ошибки

Используется для выборок за пределами изображения при clamp = false.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `1`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.clamp = false;
filter.alpha = 1;
trace(filter.alpha);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#alpha)
