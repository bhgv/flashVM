# flash.filters.DropShadowFilter.clone

[English](../en/flash.filters.DropShadowFilter.clone.md)

Копирует настройки эффекта в отдельный DropShadowFilter.

## Синтаксис

```actionscript
filter.clone():DropShadowFilter
```

## Результат и ошибки

Возвращает независимый фильтр с нормализованными текущими параметрами. Правки копии не меняют оригинал.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Измените силу эффекта у копии. В Output появится прежняя сила оригинала `1`.

```actionscript
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
var copy = filter.clone();
copy.strength = 4;
trace(filter.strength);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#clone%28%29)
