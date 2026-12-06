# flash.filters.GradientBevelFilter.strength

[English](../en/flash.filters.GradientBevelFilter.strength.md)

Множитель покрытия эффекта. Единица соответствует обычной силе без усиления.

## Синтаксис

```actionscript
filter.strength:Number
```

## Результат и ошибки

По умолчанию 1. FlashVM ограничивает значение при обработке диапазоном 0–255. Увеличение усиливает эффект. Непрозрачность цвета регулируется отдельно свойствами alpha. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `3`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.strength = 3;
trace(filter.strength);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.quality](flash.filters.GradientBevelFilter.quality.md) · [flash.filters.GradientBevelFilter.knockout](flash.filters.GradientBevelFilter.knockout.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#strength)
