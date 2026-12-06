# flash.filters.GradientBevelFilter.clone

[English](../en/flash.filters.GradientBevelFilter.clone.md)

Копирует настройки эффекта в отдельный GradientBevelFilter.

## Синтаксис

```actionscript
filter.clone():GradientBevelFilter
```

## Результат и ошибки

Возвращает независимый фильтр с нормализованными текущими параметрами. Три массива градиента копируются. Правки копии не меняют оригинал.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Измените последний цвет копии. В оригинале эта точка остаётся белой, поэтому в Output будет `16777215`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
var copy = filter.clone();
var colors = copy.colors;
colors[1] = 65280;
var original = filter.colors;
trace(original[1]);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L117) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#clone%28%29)
