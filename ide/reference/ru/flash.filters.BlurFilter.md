# flash.filters.BlurFilter

[English](../en/flash.filters.BlurFilter.md)

Смягчает слой или растр разделимым прямоугольным размытием. Независимые ширины позволяют сильнее размягчить одну ось.

## Синтаксис

```actionscript
new flash.filters.BlurFilter([blurX:Number = 4], [blurY:Number = 4], [quality:Number = 1])
```

## Параметры

- `blurX` — Ширина окна размытия в пикселях по горизонтали. По умолчанию 4, пределы 0–255.
- `blurY` — Ширина окна размытия в пикселях по вертикали. По умолчанию 4, пределы 0–255.
- `quality` — Число проходов, по умолчанию 1. FlashVM отбрасывает дробную часть и ограничивает 0–15. Ноль оставляет результат без размытия.

## Результат и ошибки

Возвращает фильтр для повторного применения или копирования. Неконечные аргументы дают ошибку. FlashVM размывает временные предумноженные каналы и может расширять результат прозрачными полями. Размер получателя можно определить через generateFilterRect.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

При одном проходе с шириной 5 добавляются два пикселя сверху и снизу растра высотой 3. В Output появится `7`.

```actionscript
var image = flash.display.BitmapData(4, 3, false, 0);
var blur = flash.filters.BlurFilter(3, 5, 1);
var extent = image.generateFilterRect(image.rectangle, blur);
trace(extent.height);
```

[flash.filters](flash.filters.md) · [flash.filters.BlurFilter.blurX](flash.filters.BlurFilter.blurX.md) · [flash.filters.BlurFilter.blurY](flash.filters.BlurFilter.blurY.md) · [flash.filters.BlurFilter.quality](flash.filters.BlurFilter.quality.md) · [flash.filters.BlurFilter.clone](flash.filters.BlurFilter.clone.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/BLUR_FILTER.md) · [Реализация](../../../flashVM/src/standard/blur.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html)
