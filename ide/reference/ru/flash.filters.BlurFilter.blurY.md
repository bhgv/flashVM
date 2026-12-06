# flash.filters.BlurFilter.blurY

[English](../en/flash.filters.BlurFilter.blurY.md)

Задаёт вертикальное окно размытия на один проход в пикселях.

## Синтаксис

```actionscript
filter.blurY:Number
```

## Результат и ошибки

По умолчанию 4. FlashVM ограничивает конечные значения диапазоном 0–255. При ширине не больше 1 ось остаётся резкой. Более сильное размытие требует дополнительных полей.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените вертикальное окно размытия. В Output появится `9`.

```actionscript
var filter = flash.filters.BlurFilter();
filter.blurY = 9;
trace(filter.blurY);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.BlurFilter.blurX](flash.filters.BlurFilter.blurX.md) · [flash.filters.BlurFilter.quality](flash.filters.BlurFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/BLUR_FILTER.md) · [Реализация](../../../flashVM/src/standard/blur.cpp#L18) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#blurY)
