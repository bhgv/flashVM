# flash.filters.ConvolutionFilter

[English](../en/flash.filters.ConvolutionFilter.md)

Выбирает прямоугольную окрестность каждого пикселя и обрабатывает её ядром. Набор весов даёт размытие, повышение резкости или поиск границ.

## Синтаксис

```actionscript
new flash.filters.ConvolutionFilter(matrixX:Number, matrixY:Number, matrix:Array, [divisor:Number = 1], [bias:Number = 0], [preserveAlpha:Boolean = true], [clamp:Boolean = true], [color:Number = 0], [alpha:Number = 0])
```

## Параметры

- `matrixX` — Ширина ядра, ограниченная целым диапазоном 0–15.
- `matrixY` — Высота ядра, ограниченная целым диапазоном 0–15.
- `matrix` — Веса ядра по строкам, до 225 элементов. Пропущенные элементы заполняются нулями.
- `divisor` — Нормирующий коэффициент взвешенной суммы. По умолчанию 1. При расчёте нуль действует как единица.
- `bias` — Смещение в байтовых единицах после деления. По умолчанию 0.
- `preserveAlpha` — True по умолчанию берёт альфа-канал центрального пикселя. False применяет свёртку и к альфа-каналу.
- `clamp` — True по умолчанию повторяет ближайший край источника при выборке за границами. False использует заданный цвет и альфа-канал замены.
- `color` — Цвет `0xRRGGBB` для выборки за границами при clamp = false. По умолчанию чёрный.
- `alpha` — Непрозрачность цвета замены у края как доля от 0 до 1. По умолчанию 0.

## Результат и ошибки

Возвращает типизированный фильтр с собственными коэффициентами. Пустое ядро сохраняет пиксели. Границы результата сохраняются, а соседние пиксели источника могут влиять на расчёт у границы копируемой области.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Усредните три отсчёта RGB по горизонтали. Красный 255 в единственном пикселе превратится в красный 85 у среднего пикселя. В Output появится `5570560`.

```actionscript
var source = flash.display.BitmapData(3, 1, false, 0);
var target = flash.display.BitmapData(3, 1, false, 0);
var point = flash.geom.Point(0, 0);
source.setPixel(1, 0, 16711680);
var filter = flash.filters.ConvolutionFilter(3, 1, [1, 1, 1], 3);
target.applyFilter(source, source.rectangle, point, filter);
trace(target.getPixel(1, 0));
```

[flash.filters](flash.filters.md) · [flash.filters.ConvolutionFilter.matrix](flash.filters.ConvolutionFilter.matrix.md) · [flash.filters.ConvolutionFilter.divisor](flash.filters.ConvolutionFilter.divisor.md) · [flash.filters.ConvolutionFilter.clamp](flash.filters.ConvolutionFilter.clamp.md) · [flash.filters.ConvolutionFilter.clone](flash.filters.ConvolutionFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/CONVOLUTION_FILTER.md) · [Реализация](../../../flashVM/src/standard/convolution.cpp#L390) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/ConvolutionFilter.html)
