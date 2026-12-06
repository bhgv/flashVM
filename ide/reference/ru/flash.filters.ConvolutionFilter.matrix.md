# flash.filters.ConvolutionFilter.matrix

[English](../en/flash.filters.ConvolutionFilter.matrix.md)

Веса ядра по строкам, до 225 элементов. Пропущенные элементы заполняются нулями.

## Синтаксис

```actionscript
filter.matrix:Array
```

## Результат и ошибки

Чтение даёт независимую копию. Чтобы изменить фильтр, присвойте обновлённый массив. Короткий массив дополняется, если этого требуют размеры.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените параметр ядра выборки размером 3 × 1. В Output появится `4`.

```actionscript
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
var kernel = filter.matrix;
kernel[1] = 4;
filter.matrix = kernel;
var latest = filter.matrix;
trace(latest[1]);
```

[flash.filters.ConvolutionFilter](flash.filters.ConvolutionFilter.md) · [flash.filters.ConvolutionFilter.matrixX](flash.filters.ConvolutionFilter.matrixX.md) · [flash.filters.ConvolutionFilter.matrixY](flash.filters.ConvolutionFilter.matrixY.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L12) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html#matrix)
