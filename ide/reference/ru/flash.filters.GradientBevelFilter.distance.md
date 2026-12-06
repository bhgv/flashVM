# flash.filters.GradientBevelFilter.distance

[English](../en/flash.filters.GradientBevelFilter.distance.md)

Смещение в пикселях вдоль заданного направления. Отрицательное значение меняет направление.

## Синтаксис

```actionscript
filter.distance:Number
```

## Результат и ошибки

По умолчанию 4. FlashVM ограничивает смещение при отрисовке диапазоном от −32767 до 32767. Угол перемещает эффект вокруг источника. Чтобы обновить слой, измените копию из `filters` и присвойте массив снова.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Установите параметр эффекта перед присваиванием слою. В Output появится `6`.

```actionscript
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.distance = 6;
trace(filter.distance);
```

[flash.filters.GradientBevelFilter](flash.filters.GradientBevelFilter.md) · [flash.filters.GradientBevelFilter.angle](flash.filters.GradientBevelFilter.angle.md) · [flash.filters.GradientBevelFilter.blurX](flash.filters.GradientBevelFilter.blurX.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html#distance)
