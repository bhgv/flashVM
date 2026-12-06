# flash.filters.GlowFilter.blurY

[English](../en/flash.filters.GlowFilter.blurY.md)

Вертикальный диаметр размытия в пикселях для смягчения покрытия эффекта.

## Синтаксис

```actionscript
filter.blurY:Number
```

## Результат и ошибки

По умолчанию 6. Растеризатор ограничивает ширину от 0 до 255. Большие значения могут увеличить поля сверху и снизу. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `11`.

```actionscript
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
filter.blurY = 11;
trace(filter.blurY);
```

[flash.filters.GlowFilter](flash.filters.GlowFilter.md) · [flash.filters.GlowFilter.blurX](flash.filters.GlowFilter.blurX.md) · [flash.filters.GlowFilter.quality](flash.filters.GlowFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html#blurY)
