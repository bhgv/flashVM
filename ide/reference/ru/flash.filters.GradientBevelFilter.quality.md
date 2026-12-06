# flash.filters.GradientBevelFilter.quality

[English](../en/flash.filters.GradientBevelFilter.quality.md)

Число проходов размытия, формирующих эффект. По умолчанию 1.

## Синтаксис

```actionscript
filter.quality:Number
```

## Результат и ошибки

FlashVM усекает число проходов до целого и ограничивает 0–31. Больше проходов даёт более плавный край и требует дополнительной растеризации. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `2`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.quality = 2;
trace(filter.quality);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.blurX](flash.filters.GradientBevelFilter.blurX.md) · [flash.filters.GradientBevelFilter.blurY](flash.filters.GradientBevelFilter.blurY.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#quality)
