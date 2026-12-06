# flash.filters.GlowFilter.inner

[English](../en/flash.filters.GlowFilter.inner.md)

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
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.inner = true;
trace(filter.inner);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.knockout](flash.filters.GlowFilter.knockout.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#inner)
