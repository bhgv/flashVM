# flash.filters

[English](../en/flash.filters.md)

Классы Flash 8 для обработки пикселей BitmapData и слоёв MovieClip, Button и TextField. [BitmapFilter](flash.filters.BitmapFilter.md) — общий базовый класс. Растровую операцию определяет конкретный фильтр.

## Фильтры

| Эффект | Класс |
| --- | --- |
| Размытие | [BlurFilter](flash.filters.BlurFilter.md) |
| Преобразование каналов | [ColorMatrixFilter](flash.filters.ColorMatrixFilter.md), [ConvolutionFilter](flash.filters.ConvolutionFilter.md) |
| Смещение по карте | [DisplacementMapFilter](flash.filters.DisplacementMapFilter.md) |
| Тень и свечение | [DropShadowFilter](flash.filters.DropShadowFilter.md), [GlowFilter](flash.filters.GlowFilter.md), [GradientGlowFilter](flash.filters.GradientGlowFilter.md) |
| Скос | [BevelFilter](flash.filters.BevelFilter.md), [GradientBevelFilter](flash.filters.GradientBevelFilter.md) |

## Применение и границы

Для сцены присвойте массив в [MovieClip.filters](MovieClip.filters.md) или [TextField.filters](TextField.filters.md). Порядок в массиве определяет порядок обработки. При чтении и присваивании сцена копирует настройки. Чтобы применить изменение, присвойте изменённый массив снова.

Для BitmapData вызовите [applyFilter](flash.display.BitmapData.applyFilter.md). До выделения растра оцените поля выхода через [generateFilterRect](flash.display.BitmapData.generateFilterRect.md). Например, один проход размытия с шириной 3 добавляет по пикселю с каждой стороны растра 4 × 3. Итоговый прямоугольник начинается в (−1, −1) и имеет размер 6 × 5.

![Границы фильтра BlurFilter](../images/filter-bounds-ru.svg)

## Пример

Добавьте зелёное свечение к синей плашке. Получите копию массива, увеличьте горизонтальную ширину размытия и присвойте массив снова. В Output появится `12`. Очистите эффекты присваиванием пустого массива `preview.filters = []`.

```actionscript
var preview = _root.createEmptyMovieClip("preview", 12);
preview.beginFill(3434393);
preview.moveTo(20, 20);
preview.lineTo(120, 20);
preview.lineTo(120, 60);
preview.lineTo(20, 60);
preview.endFill();
var glow = flash.filters.GlowFilter(65280, 1, 7, 7);
preview.filters = [glow];
var changes = preview.filters;
var effect = changes[0];
effect.blurX = 12;
preview.filters = changes;
var applied = preview.filters;
var saved = applied[0];
trace(saved.blurX);
```

## Доступность

Flash Player 8 и FlashVM AVM1. Примеры вызывают встроенные фабрики FlashVM напрямую. В классическом ActionScript 2 пишите конструктор с `new`. Для отображения на сцене нужен растеризатор. Тени и скосы через BitmapData требуют прозрачного получателя.

[Руководство по фильтрам и маскам](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Привязка фильтров к сцене](../../../flashVM/src/standard/clip_filters.cpp) · [Пакет Flash AS2](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/package-detail.html)
