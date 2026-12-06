# flash.filters.GradientGlowFilter.angle

[English](../en/flash.filters.GradientGlowFilter.angle.md)

Направление в градусах. Ноль указывает вправо, положительные углы идут по часовой стрелке при оси Y вниз.

## Синтаксис

```actionscript
filter.angle:Number
```

## Результат и ошибки

По умолчанию 45 градусов. При рисовании FlashVM ограничивает диапазон от −360 до 360. Величина смещения задаётся через distance. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `90`.

```actionscript
var filter = flash.filters.GradientGlowFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.angle = 90;
trace(filter.angle);
```

[flash.filters.GradientGlowFilter](flash.filters.GradientGlowFilter.md) · [flash.filters.GradientGlowFilter.distance](flash.filters.GradientGlowFilter.distance.md) · [flash.filters.GradientGlowFilter.blurY](flash.filters.GradientGlowFilter.blurY.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientGlowFilter.html#angle)
