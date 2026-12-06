# flash.filters.DropShadowFilter

[English](../en/flash.filters.DropShadowFilter.md)

Создаёт размытую тень силуэта под заданным углом и на заданном расстоянии, затем смешивает её с исходной графикой.

## Синтаксис

```actionscript
new flash.filters.DropShadowFilter([distance:Number = 4], [angle:Number = 45], [color:Number = 0], [alpha:Number = 1], [blurX:Number = 4], [blurY:Number = 4], [strength:Number = 1], [quality:Number = 1], [inner:Boolean = false], [knockout:Boolean = false], [hideObject:Boolean = false])
```

## Параметры

- `distance` — Смещение в пикселях вдоль заданного направления. Отрицательное значение меняет направление.
- `angle` — Направление в градусах. Ноль указывает вправо, положительные углы идут по часовой стрелке при оси Y вниз.
- `color` — Цвет эффекта RGB `0xRRGGBB`. По умолчанию 0.
- `alpha` — Непрозрачность цвета эффекта от 0 до 1. Умножает покрытие размытого силуэта.
- `blurX` — Горизонтальный диаметр размытия в пикселях для смягчения покрытия эффекта. По умолчанию 4.
- `blurY` — Вертикальный диаметр размытия в пикселях для смягчения покрытия эффекта. По умолчанию 4.
- `strength` — Множитель покрытия эффекта. Единица соответствует обычной силе без усиления. По умолчанию 1.
- `quality` — Число проходов размытия, формирующих эффект. По умолчанию 1.
- `inner` — True размещает эффект внутри силуэта, false — снаружи.
- `knockout` — Показывает эффект с вычитанием исходного рисунка. По умолчанию false.
- `hideObject` — Показывает тень без исходного изображения.

## Результат и ошибки

Возвращает типизированный эффект с нормализованными параметрами конструктора. Присвойте его массиву filters объекта сцены или передайте в applyFilter прозрачного BitmapData. Для размещения эффекта с дополнительными полями используйте generateFilterRect.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Используйте наружное покрытие для источника шириной четыре пикселя. В Output будет `true`, если для результата нужны боковые поля.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var filter = flash.filters.DropShadowFilter(4, 0, 0, 1, 3, 3);
var bounds = image.generateFilterRect(image.rectangle, filter);
trace(!!Math.max(0, bounds.width - image.width));
```

[flash.filters](flash.filters.md) · [flash.filters.DropShadowFilter.clone](flash.filters.DropShadowFilter.clone.md) · [flash.filters.DropShadowFilter.blurX](flash.filters.DropShadowFilter.blurX.md) · [flash.filters.DropShadowFilter.strength](flash.filters.DropShadowFilter.strength.md) · [flash.filters.DropShadowFilter.inner](flash.filters.DropShadowFilter.inner.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L77) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DropShadowFilter.html)
