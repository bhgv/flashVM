# flash.filters.BlurFilter.quality

[English](../en/flash.filters.BlurFilter.quality.md)

Задаёт число проходов прямоугольного размытия.

## Синтаксис

```actionscript
filter.quality:Number
```

## Результат и ошибки

По умолчанию 1. FlashVM округляет конечное число вниз и ограничивает 0–15. Ноль проходов сохраняет исходные пиксели. Рост числа проходов расширяет область размытия и увеличивает объём обработки.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Присвойте дробное число и прочитайте целое значение. В Output появится `2`.

```actionscript
var filter = flash.filters.BlurFilter(3, 3);
filter.quality = 5 / 2;
trace(filter.quality);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.BlurFilter.blurX](flash.filters.BlurFilter.blurX.md) · [flash.filters.BlurFilter.blurY](flash.filters.BlurFilter.blurY.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/BLUR_FILTER.md) · [Реализация](../../../flashVM/src/standard/blur.cpp#L18) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#quality)
