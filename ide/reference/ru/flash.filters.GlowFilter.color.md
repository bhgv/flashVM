# flash.filters.GlowFilter.color

[English](../en/flash.filters.GlowFilter.color.md)

Цвет эффекта RGB `0xRRGGBB`.

## Синтаксис

```actionscript
filter.color:Number
```

## Результат и ошибки

По умолчанию 0xFF0000. Задайте непрозрачность через alpha для окрашенного эффекта. При рисовании используются младшие 24 бита нормализованного цвета. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `65280`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.color = 65280;
trace(filter.color);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.alpha](flash.filters.GlowFilter.alpha.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#color)
