# flash.filters.ConvolutionFilter.preserveAlpha

[English](../en/flash.filters.ConvolutionFilter.preserveAlpha.md)

True по умолчанию берёт альфа-канал центрального пикселя. False применяет свёртку и к альфа-каналу.

## Синтаксис

```actionscript
filter.preserveAlpha:Boolean
```

## Результат и ошибки

Непрозрачный получатель всегда сохраняет альфа-канал 255.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `false`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
filter.preserveAlpha = false;
trace(filter.preserveAlpha);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#preserveAlpha)
