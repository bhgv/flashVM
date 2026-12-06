# flash.filters.BlurFilter.blurX

[English](../en/flash.filters.BlurFilter.blurX.md)

Задаёт горизонтальное окно размытия на один проход в пикселях.

## Синтаксис

```actionscript
filter.blurX:Number
```

## Результат и ошибки

По умолчанию 4. FlashVM ограничивает конечные значения диапазоном 0–255. При ширине не больше 1 ось остаётся резкой. Более сильное размытие требует дополнительных полей.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените горизонтальное окно размытия. В Output появится `7`.

```actionscript
var filter = flash.filters.BlurFilter();
filter.blurX = 7;
trace(filter.blurX);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.filters.BlurFilter.blurY](flash.filters.BlurFilter.blurY.md) · [flash.filters.BlurFilter.quality](flash.filters.BlurFilter.quality.md) · [flash.display.BitmapData.generateFilterRect](flash.display.BitmapData.generateFilterRect.md) · [Руководство по реализации](../../../flashVM/doc/BLUR_FILTER.md) · [Реализация](../../../flashVM/src/standard/blur.cpp#L18) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#blurX)
