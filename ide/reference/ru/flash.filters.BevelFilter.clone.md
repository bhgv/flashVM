# flash.filters.BevelFilter.clone

[English](../en/flash.filters.BevelFilter.clone.md)

Копирует настройки эффекта в отдельный BevelFilter.

## Синтаксис

```actionscript
filter.clone():BevelFilter
```

## Результат и ошибки

Возвращает независимый фильтр с нормализованными текущими параметрами. Правки копии не меняют оригинал.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Измените силу эффекта у копии. В Output появится прежняя сила оригинала `1`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
var copy = filter.clone();
copy.strength = 4;
trace(filter.strength);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#clone%28%29)
