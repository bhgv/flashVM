# flash.filters.BevelFilter.highlightColor

[English](../en/flash.filters.BevelFilter.highlightColor.md)

Цвет RGB освещённого края скоса.

## Синтаксис

```actionscript
filter.highlightColor:Number
```

## Результат и ошибки

По умолчанию белый. Непрозрачность задайте через highlightAlpha, цвет противоположного края — через shadowColor. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `16776960`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.highlightColor = 16776960;
trace(filter.highlightColor);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.highlightAlpha](flash.filters.BevelFilter.highlightAlpha.md) · [flash.filters.BevelFilter.shadowColor](flash.filters.BevelFilter.shadowColor.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#highlightColor)
