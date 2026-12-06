# flash.filters.DisplacementMapFilter

[English](../en/flash.filters.DisplacementMapFilter.md)

Использует пиксели второй карты для смещения координат выборки источника. Позволяет получить волны и деформации без изменения исходного bitmap.

## Синтаксис

```actionscript
new flash.filters.DisplacementMapFilter(mapBitmap:BitmapData, mapPoint:Point, componentX:Number, componentY:Number, scaleX:Number, scaleY:Number, [mode:String = "wrap"], [color:Number = 0], [alpha:Number = 0])
```

## Параметры

- `mapBitmap` — Живой растр со значениями карты смещения. Фильтр сохраняет ссылку на него.
- `mapPoint` — Координаты левого верхнего пикселя карты относительно источника. По умолчанию (0, 0).
- `componentX` — Канал карты для горизонтального движения. Красный 1, зелёный 2, синий 4, альфа 8. Ноль выключает ось.
- `componentY` — Канал карты для вертикального движения. Красный 1, зелёный 2, синий 4, альфа 8. Ноль выключает ось.
- `scaleX` — Горизонтальный множитель смещения. При обработке bitmap сдвиг X выборки равен `(компонент − 128) * scaleX / 256` пикселей.
- `scaleY` — Вертикальный множитель смещения. При обработке bitmap сдвиг Y выборки равен `(компонент − 128) * scaleY / 256` пикселей.
- `mode` — Режим выборки за источником. `wrap` переносит на противоположный край, `clamp` берёт ближний край, `ignore` сохраняет исходный пиксель, `color` подставляет цвет.
- `color` — Цвет RGB для пикселей за границами в режиме `color`. По умолчанию чёрный.
- `alpha` — Непрозрачность в режиме `color`. С цветом по умолчанию ноль даёт прозрачный чёрный.

## Результат и ошибки

Возвращает фильтр с копией начала координат и ссылкой на карту. Для участка без пикселя карты сохраняется исходный отсчёт. Правки живой карты влияют на последующие применения. Границы растрового фильтра сохраняются.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Передавайте типизированный объект в фильтр растра или слоя сцены.

## Пример

При красном канале карты 192 и горизонтальном множителе 4 пиксель 0 результата берёт пиксель 1 источника. В Output появится `65280`.

```actionscript
var map = flash.display.BitmapData(4, 1, false, 12615808);
var origin = flash.geom.Point(0, 0);
var filter = flash.filters.DisplacementMapFilter(map, origin, 1, 0, 4, 0, "wrap");
var source = flash.display.BitmapData(4, 1, false, 0);
var target = flash.display.BitmapData(4, 1, false, 0);
source.setPixel(1, 0, 65280);
target.applyFilter(source, source.rectangle, origin, filter);
trace(target.getPixel(0, 0));
```

[flash.filters](flash.filters.md) · [flash.filters.DisplacementMapFilter.mapBitmap](flash.filters.DisplacementMapFilter.mapBitmap.md) · [flash.filters.DisplacementMapFilter.componentX](flash.filters.DisplacementMapFilter.componentX.md) · [flash.filters.DisplacementMapFilter.mode](flash.filters.DisplacementMapFilter.mode.md) · [flash.filters.DisplacementMapFilter.clone](flash.filters.DisplacementMapFilter.clone.md) · [flash.display.BitmapData.applyFilter](flash.display.BitmapData.applyFilter.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/displacement_filter.cpp#L246) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/filters/DisplacementMapFilter.html)
