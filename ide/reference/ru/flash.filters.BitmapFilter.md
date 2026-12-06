# flash.filters.BitmapFilter

[English](../en/flash.filters.BitmapFilter.md)

Общий базовый класс типизированных растровых фильтров Flash. Задаёт общий тип и операцию clone.

## Синтаксис

```actionscript
new flash.filters.BitmapFilter()
```

## Результат и ошибки

FlashVM умеет создавать базовый объект для проверки типа или копирования. Для обработки пикселей передайте конкретный поддерживаемый эффект, например BlurFilter, ColorMatrixFilter или ConvolutionFilter.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Создайте и скопируйте пустой базовый экземпляр во FlashVM. В Output появится `true`.

```actionscript
var base = flash.filters.BitmapFilter();
var separate = base.clone();
trace(!!separate);
```

[flash.filters](flash.filters.md) · [flash.filters.BitmapFilter.clone](flash.filters.BitmapFilter.clone.md) · [flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.ColorMatrixFilter](flash.filters.ColorMatrixFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/filter.cpp#L141) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BitmapFilter.html)
