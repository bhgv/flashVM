# flash.filters.BevelFilter.shadowAlpha

[English](../en/flash.filters.BevelFilter.shadowAlpha.md)

Непрозрачность затенённого края скоса от 0 до 1.

## Синтаксис

```actionscript
filter.shadowAlpha:Number
```

## Результат и ошибки

По умолчанию 1. Ноль убирает вклад цвета тени. Блик управляется своей непрозрачностью. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `0.5`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.shadowAlpha = 1 / 2;
trace(filter.shadowAlpha);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.shadowColor](flash.filters.BevelFilter.shadowColor.md) · [flash.filters.BevelFilter.highlightAlpha](flash.filters.BevelFilter.highlightAlpha.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#shadowAlpha)
