# flash.filters.BevelFilter.type

[English](../en/flash.filters.BevelFilter.type.md)

Выберите `inner`, `outer` или `full`, чтобы разместить эффект относительно контура.

## Синтаксис

```actionscript
filter.type:String
```

## Результат и ошибки

По умолчанию `inner`. Для покрытия снаружи используйте `outer`, с обеих сторон края — `full`. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `outer`.

```actionscript
var filter = flash.filters.BevelFilter(2, 45, 16777215, 1, 0, 1);
filter.type = "outer";
trace(filter.type);
```

[flash.filters.BevelFilter](flash.filters.BevelFilter.md) · [flash.filters.BevelFilter.distance](flash.filters.BevelFilter.distance.md) · [flash.filters.BevelFilter.knockout](flash.filters.BevelFilter.knockout.md) · [MovieClip.filters](MovieClip.filters.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BevelFilter.html#type)
