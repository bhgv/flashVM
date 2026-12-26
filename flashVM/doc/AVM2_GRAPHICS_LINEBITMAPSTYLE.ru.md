# Graphics.lineBitmapStyle

[English](AVM2_GRAPHICS_LINEBITMAPSTYLE.md) · [GraphicsStroke](AVM2_SWF10_GRAPHICS_STROKE.ru.md) · [Bitmap-стиль](AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md)

Выбирает bitmap-стиль текущей включённой обводки Graphics. Сначала вызовите lineStyle, чтобы назначить толщину и форму линии; bitmap-метод не меняет эти селекторы. Поддерживается допущенным runtime SWF 10, не виден вызывающим роликам SWF 9.

```actionscript
graphics.lineBitmapStyle(bitmap:BitmapData, matrix:Matrix = null,
    repeat:Boolean = true, smooth:Boolean = false):void
```

| Аргумент | Назначение |
|---|---|
| bitmap | Живой bitmap этого контекста; null выключает текущую обводку. |
| matrix | Необязательная нативная Matrix отображения пикселей bitmap в локальные координаты рисования. Null — единичная. Коэффициенты конечны и ограничены ±1000000; модуль определителя не меньше 1e-20. |
| repeat | true повторяет изображение; false использует общий семплер без повторения. |
| smooth | false — выбор ближайшего пикселя; true — существующий билинейный семплер с premultiplied alpha. |

Возвращает void. Если обводка не включена, стиль не публикуется. При включённой обводке освобождённый bitmap или неверная матрица вызывает ArgumentError 2004. Неверное число/тип аргументов проверяются общим диспетчером Graphics. Растр держит живую идентичность bitmap и копию матрицы независимо от заливки фигуры. Следующий lineStyle либо lineGradientStyle заменяет текущую обводку без изменения ранее нарисованных частей. Общая нативная функция bitmap-стиля используется также GraphicsStroke; отдельной реализации для интерпретатора нет.

```actionscript
var image:BitmapData = new BitmapData(2, 2, false, 0x0080ff);
graphics.lineStyle(8);
graphics.lineBitmapStyle(image);
graphics.moveTo(20, 20);
graphics.lineTo(100, 20);
```

[Диспетчер](../src/avm2/graphics.cpp) · [Публикация стиля](../src/standard/bitmap_fill.cpp) · [Регрессия живых пикселей](../tests/fixtures/avm2/graphics_stroke_data/GraphicsStrokeDataMovie.as) · [Урок](../examples/actionscript/swf10_graphics_stroke/README.ru.md).

Поведение null, пределы и публикация без callback — политика FlashVM. [Перспективные обводки normal положительной ширины](FVM_PATH_STROKE_OUTLINE.ru.md) используют обратную локальную выборку bitmap. Совместимость с физическим Flash Player, экранозависимые перспективные режимы и загрузчики смешанных версий не сертифицированы.
