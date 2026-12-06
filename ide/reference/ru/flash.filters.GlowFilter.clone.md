# flash.filters.GlowFilter.clone

[English](../en/flash.filters.GlowFilter.clone.md)

Копирует настройки эффекта в отдельный GlowFilter.

## Синтаксис

```actionscript
filter.clone():GlowFilter
```

## Результат и ошибки

Возвращает независимый фильтр с нормализованными текущими параметрами. Правки копии не меняют оригинал.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Измените силу эффекта у копии. В Output появится прежняя сила оригинала `2`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
var copy = filter.clone();
copy.strength = 4;
trace(filter.strength);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#clone%28%29)
