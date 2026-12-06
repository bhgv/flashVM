# flash.filters.DropShadowFilter.inner

[English](../en/flash.filters.DropShadowFilter.inner.md)

True размещает эффект внутри силуэта, false — снаружи.

## Синтаксис

```actionscript
filter.inner:Boolean
```

## Результат и ошибки

По умолчанию false. Внутренний эффект ограничивается силуэтом источника и подходит для оформления в его границах. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `true`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.inner = true;
trace(filter.inner);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.knockout](flash.filters.DropShadowFilter.knockout.md) · [flash.filters.DropShadowFilter.strength](flash.filters.DropShadowFilter.strength.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#inner)
