# flash.filters.DropShadowFilter.distance

[English](../en/flash.filters.DropShadowFilter.distance.md)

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
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
filter.distance = 6;
trace(filter.distance);
```

[flash.filters.DropShadowFilter](flash.filters.DropShadowFilter.md) · [flash.filters.DropShadowFilter.angle](flash.filters.DropShadowFilter.angle.md) · [flash.filters.DropShadowFilter.blurX](flash.filters.DropShadowFilter.blurX.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_values.cpp#L200) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html#distance)
