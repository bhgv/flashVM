# flash.filters.BevelFilter.knockout

[English](../en/flash.filters.BevelFilter.knockout.md)

Показывает эффект с вычитанием исходного рисунка. По умолчанию false.

## Синтаксис

```actionscript
filter.knockout:Boolean
```

## Результат и ошибки

Используйте прозрачный растр, чтобы сохранить покрытие и прозрачные области результата. Параметр учитывается при применении или захвате фильтра. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `true`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.knockout = true;
trace(filter.knockout);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.type](flash.filters.BevelFilter.type.md) · [flash.filters.BevelFilter.strength](flash.filters.BevelFilter.strength.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#knockout)
