# flash.filters.GradientBevelFilter.ratios

[English](../en/flash.filters.GradientBevelFilter.ratios.md)

Положения точек градиента от 0 до 255. Ноль и 255 задают края палитры.

## Синтаксис

```actionscript
filter.ratios:Array
```

## Результат и ошибки

Задайте положения по возрастанию для предсказуемого градиента. FlashVM сохраняет до 15 общих позиций трёх массивов. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Сдвиньте обе точки внутрь диапазона и прочитайте второе положение. В Output появится `224`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.ratios = [32, 224];
var positions = filter.ratios;
trace(positions[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.colors](flash.filters.GradientBevelFilter.colors.md) · [flash.filters.GradientBevelFilter.alphas](flash.filters.GradientBevelFilter.alphas.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L128) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#ratios)
