# flash.filters.GradientBevelFilter

[English](../en/flash.filters.GradientBevelFilter.md)

Окрашивает скосы градиентной палитрой из нескольких точек. Направление и смещение задают взаимное положение светлого и тёмного краёв.

## Синтаксис

```actionscript
new flash.filters.GradientBevelFilter([distance:Number = 4], [angle:Number = 45], [colors:Array], [alphas:Array], [ratios:Array], [blurX:Number = 4], [blurY:Number = 4], [strength:Number = 1], [quality:Number = 1], [type:String = "inner"], [knockout:Boolean = false])
```

## Параметры

- `distance` — Смещение в пикселях вдоль заданного направления. Отрицательное значение меняет направление.
- `angle` — Направление в градусах. Ноль указывает вправо, положительные углы идут по часовой стрелке при оси Y вниз.
- `colors` — Цвета RGB точек градиента. Каждая позиция соответствует элементам с тем же индексом в alphas и ratios.
- `alphas` — Непрозрачности точек градиента от 0 до 1.
- `ratios` — Положения точек градиента от 0 до 255. Ноль и 255 задают края палитры.
- `blurX` — Горизонтальный диаметр размытия в пикселях для смягчения покрытия эффекта. По умолчанию 4.
- `blurY` — Вертикальный диаметр размытия в пикселях для смягчения покрытия эффекта. По умолчанию 4.
- `strength` — Множитель покрытия эффекта. Единица соответствует обычной силе без усиления. По умолчанию 1.
- `quality` — Число проходов размытия, формирующих эффект. По умолчанию 1.
- `type` — Выберите `inner`, `outer` или `full`, чтобы разместить эффект относительно контура.
- `knockout` — Показывает эффект с вычитанием исходного рисунка. По умолчанию false.

## Результат и ошибки

Возвращает типизированный эффект с нормализованными параметрами конструктора. Присвойте его массиву filters объекта сцены или передайте в applyFilter прозрачного BitmapData. Для размещения эффекта с дополнительными полями используйте generateFilterRect.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Эффекты тени и скоса для BitmapData используют прозрачное назначение.

## Пример

Используйте наружное покрытие для источника шириной четыре пикселя. В Output будет `true`, если для результата нужны боковые поля.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var filter = flash.filters.GradientBevelFilter(2, 45, [0, 16777215], [0, 1], [0, 255], 3, 3);
filter.type = "outer";
var bounds = image.generateFilterRect(image.rectangle, filter);
trace(!!Math.max(0, bounds.width - image.width));
```

[flash.filters](flash.filters.md) · [flash.filters.GradientBevelFilter.clone](flash.filters.GradientBevelFilter.clone.md) · [flash.filters.GradientBevelFilter.blurX](flash.filters.GradientBevelFilter.blurX.md) · [flash.filters.GradientBevelFilter.strength](flash.filters.GradientBevelFilter.strength.md) · [flash.filters.GradientBevelFilter.type](flash.filters.GradientBevelFilter.type.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/shade_filter_classes.cpp#L77) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/GradientBevelFilter.html)
