# flash.filters.GradientGlowFilter.alphas

[English](../en/flash.filters.GradientGlowFilter.alphas.md)

Непрозрачности точек градиента от 0 до 1.

## Синтаксис

```actionscript
filter.alphas:Array
```

## Результат и ошибки

При захвате градиента значения приводятся к альфа-байтам. Индексы соответствуют тем же цветам и положениям. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Задайте последней точке половинную непрозрачность. В Output появится `0.5`.

```actionscript
var filter = flash.filters.GradientGlowFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.alphas = [0, 1 / 2];
var alphas = filter.alphas;
trace(alphas[1]);
```

[flash.filters.GradientGlowFilter](flash.filters.GradientGlowFilter.md) · [flash.filters.GradientGlowFilter.colors](flash.filters.GradientGlowFilter.colors.md) · [flash.filters.GradientGlowFilter.ratios](flash.filters.GradientGlowFilter.ratios.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientGlowFilter.html#alphas)
