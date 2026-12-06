# flash.filters.GradientGlowFilter.colors

[English](../en/flash.filters.GradientGlowFilter.colors.md)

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
var filter = flash.filters.GradientGlowFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.colors = [0, 65280];
var colors = filter.colors;
trace(colors[1]);
```

[flash.filters.GradientGlowFilter](flash.filters.GradientGlowFilter.md) · [flash.filters.GradientGlowFilter.alphas](flash.filters.GradientGlowFilter.alphas.md) · [flash.filters.GradientGlowFilter.ratios](flash.filters.GradientGlowFilter.ratios.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientGlowFilter.html#colors)
