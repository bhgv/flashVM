# flash.filters.GradientBevelFilter.blurX

[English](../en/flash.filters.GradientBevelFilter.blurX.md)

Горизонтальный диаметр размытия в пикселях для смягчения покрытия эффекта.

## Синтаксис

```actionscript
filter.blurX:Number
```

## Результат и ошибки

По умолчанию 4. Растеризатор ограничивает ширину от 0 до 255. Большие значения могут увеличить поля слева и справа от источника. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `9`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.blurX = 9;
trace(filter.blurX);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.blurY](flash.filters.GradientBevelFilter.blurY.md) · [flash.filters.GradientBevelFilter.quality](flash.filters.GradientBevelFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#blurX)
