# flash.filters.DropShadowFilter.color

[English](../en/flash.filters.DropShadowFilter.color.md)

Цвет эффекта RGB `0xRRGGBB`.

## Синтаксис

```actionscript
filter.color:Number
```

## Результат и ошибки

По умолчанию 0. Задайте непрозрачность через alpha для окрашенного эффекта. При рисовании используются младшие 24 бита нормализованного цвета. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `65280`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.color = 65280;
trace(filter.color);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.alpha](flash.filters.DropShadowFilter.alpha.md) · [flash.filters.DropShadowFilter.strength](flash.filters.DropShadowFilter.strength.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#color)
