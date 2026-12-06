# flash.filters.GlowFilter

[English](../en/flash.filters.GlowFilter.md)

Создаёт мягкий ореол вокруг силуэта или свечение вдоль его внутреннего края. Свечение центрируется по силуэту.

## Синтаксис

```actionscript
new flash.filters.GlowFilter([color:Number = 0xFF0000], [alpha:Number = 1], [blurX:Number = 6], [blurY:Number = 6], [strength:Number = 2], [quality:Number = 1], [inner:Boolean = false], [knockout:Boolean = false])
```

## Параметры

- `color` — Цвет эффекта RGB `0xRRGGBB`. По умолчанию 0xFF0000.
- `alpha` — Непрозрачность цвета эффекта от 0 до 1. Умножает покрытие размытого силуэта.
- `blurX` — Горизонтальный диаметр размытия в пикселях для смягчения покрытия эффекта. По умолчанию 6.
- `blurY` — Вертикальный диаметр размытия в пикселях для смягчения покрытия эффекта. По умолчанию 6.
- `strength` — Множитель покрытия эффекта. Единица соответствует обычной силе без усиления. По умолчанию 2.
- `quality` — Число проходов размытия, формирующих эффект. По умолчанию 1.
- `inner` — True размещает эффект внутри силуэта, false — снаружи.
- `knockout` — Показывает эффект с вычитанием исходного рисунка. По умолчанию false.

## Результат и ошибки

Возвращает типизированный эффект с нормализованными параметрами конструктора. Присвойте его массиву filters объекта сцены или передайте в applyFilter прозрачного BitmapData. Для размещения эффекта с дополнительными полями используйте generateFilterRect.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Используйте наружное покрытие для источника шириной четыре пикселя. В Output будет `true`, если для результата нужны боковые поля.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var filter = flash.filters.GlowFilter(65280, 1, 5, 5);
var bounds = image.generateFilterRect(image.rectangle, filter);
trace(!!Math.max(0, bounds.width - image.width));
```

[flash.filters](flash.filters.md) · [flash.filters.GlowFilter.clone](flash.filters.GlowFilter.clone.md) · [flash.filters.GlowFilter.blurX](flash.filters.GlowFilter.blurX.md) · [flash.filters.GlowFilter.strength](flash.filters.GlowFilter.strength.md) · [flash.filters.GlowFilter.inner](flash.filters.GlowFilter.inner.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L77) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GlowFilter.html)
