# flash.filters.GradientBevelFilter.alphas

[English](../en/flash.filters.GradientBevelFilter.alphas.md)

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
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.alphas = [0, 1 / 2];
var alphas = filter.alphas;
trace(alphas[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.colors](flash.filters.GradientBevelFilter.colors.md) · [flash.filters.GradientBevelFilter.ratios](flash.filters.GradientBevelFilter.ratios.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#alphas)
