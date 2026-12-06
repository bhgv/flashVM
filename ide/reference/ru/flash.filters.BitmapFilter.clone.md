# flash.filters.BitmapFilter.clone

[English](../en/flash.filters.BitmapFilter.clone.md)

Копирует фильтр в отдельный экземпляр BitmapFilter.

## Синтаксис

```actionscript
filter.clone():BitmapFilter
```

## Результат и ошибки

Возвращает новый пустой базовый экземпляр для корректного базового фильтра. Конкретные классы переопределяют clone и копируют свои параметры.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Запишите свойство сценария у копии и прочитайте его у оригинала. В Output появится `undefined`.

```actionscript
var base = flash.filters.BitmapFilter();
var copy = base.clone();
copy.marker = "copy";
trace(base.marker);
```

[flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/filter.cpp#L166) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BitmapFilter.html#clone%28%29)
