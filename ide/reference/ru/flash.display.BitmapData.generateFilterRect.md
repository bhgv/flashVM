# flash.display.BitmapData.generateFilterRect

[English](../en/flash.display.BitmapData.generateFilterRect.md)

Вычисляет границы результата фильтра перед выделением буфера или размещением эффекта.

## Синтаксис

```actionscript
image.generateFilterRect(sourceRect:Rectangle, filter:BitmapFilter):Rectangle
```

## Параметры

- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `filter` — Экземпляр фильтра для будущего применения. Радиусы размытия, число проходов и положение тени могут менять границы.

## Результат и ошибки

Возвращает новый Rectangle. Размытие и эффекты тени могут расширить исходную область. Цветовая матрица, свёртка и смещение сохраняют её во FlashVM. Освобождённый получатель даёт −1. Неподдержанные типы вызывают ошибку.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Размытие шириной 3 пикселя добавляет по пикселю с каждой стороны растра шириной 4. В Output появится `6`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
var blur = flash.filters.BlurFilter(3, 3, 1);
var bounds = image.generateFilterRect(image.rectangle, blur);
trace(bounds.width);
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [BlurFilter](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/BlurFilter.html) · [flash.display.BitmapData.rectangle](flash.display.BitmapData.rectangle.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/bitmap_effects.cpp#L334) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#generateFilterRect%28%29)
