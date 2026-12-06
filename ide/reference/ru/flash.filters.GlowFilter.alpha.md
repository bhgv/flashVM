# flash.filters.GlowFilter.alpha

[English](../en/flash.filters.GlowFilter.alpha.md)

Непрозрачность цвета эффекта от 0 до 1. Умножает покрытие размытого силуэта.

## Синтаксис

```actionscript
filter.alpha:Number
```

## Результат и ошибки

По умолчанию 1. Ноль делает цвет эффекта прозрачным. Растеризатор хранит нормализованную альфу в 8-битном канале. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `0.5`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.alpha = 1 / 2;
trace(filter.alpha);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.color](flash.filters.GlowFilter.color.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L252) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#alpha)
