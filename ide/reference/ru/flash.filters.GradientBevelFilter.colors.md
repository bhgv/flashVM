# flash.filters.GradientBevelFilter.colors

[English](../en/flash.filters.GradientBevelFilter.colors.md)

Цвета RGB точек градиента. Каждая позиция соответствует элементам с тем же индексом в alphas и ratios.

## Синтаксис

```actionscript
filter.colors:Array
```

## Результат и ошибки

FlashVM использует до 15 общих позиций. Задайте согласованные массивы перед рисованием. Клонирование и применение к сцене копируют текущий градиент. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Замените цвет светлой точки на зелёный и прочитайте RGB. В Output появится `65280`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.colors = [0, 65280];
var colors = filter.colors;
trace(colors[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.alphas](flash.filters.GradientBevelFilter.alphas.md) · [flash.filters.GradientBevelFilter.ratios](flash.filters.GradientBevelFilter.ratios.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#colors)
