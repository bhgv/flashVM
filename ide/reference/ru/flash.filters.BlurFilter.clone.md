# flash.filters.BlurFilter.clone

[English](../en/flash.filters.BlurFilter.clone.md)

Копирует фильтр в отдельный экземпляр BlurFilter.

## Синтаксис

```actionscript
filter.clone():BlurFilter
```

## Результат и ошибки

Возвращает BlurFilter с собственными ширинами по двум осям и числом проходов. Правки одного экземпляра не затрагивают другой.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

Измените ширину у копии, затем проверьте оригинал. В Output появится `3`.

```actionscript
var original = flash.filters.BlurFilter(3, 5, 1);
var copy = original.clone();
copy.blurX = 9;
trace(original.blurX);
```

[flash.filters.BlurFilter](flash.filters.BlurFilter.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [flash.filters.BitmapFilter](flash.filters.BitmapFilter.md) · [Руководство по реализации](../../../flashVM/doc/BLUR_FILTER.md) · [Реализация](../../../flashVM/src/standard/blur.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html#clone%28%29)
