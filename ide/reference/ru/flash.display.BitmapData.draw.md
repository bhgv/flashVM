# flash.display.BitmapData.draw

[English](../en/flash.display.BitmapData.draw.md)

Выбирает пиксели изображения или растеризует MovieClip в целевой буфер. Можно преобразовать, тонировать и смешать источник.

## Синтаксис

```actionscript
target.draw(source:Object, [matrix:Matrix], [colorTransform:ColorTransform], [blendMode:Object], [clipRect:Rectangle], [smooth:Boolean = false]):Void
```

## Параметры

- `source` — Действующий BitmapData или MovieClip в текущем контексте. Клип рисуется из локального содержимого, его потомки сохраняют преобразования и видимость.
- `matrix` — Преобразование из локального пространства источника в пиксели назначения. Пропущенный аргумент или null задаёт единичную матрицу.
- `colorTransform` — Необязательные множители и смещения каналов. Пропущенное значение или null сохраняет цвет.
- `blendMode` — Поддерживаемое имя смешивания Flash или целый код 1–14. По умолчанию `normal`. Режимы alpha и erase применяются к прозрачному получателю.
- `clipRect` — Необязательный прямоугольник в пикселях назначения. Отсечение проверяет центры пикселей.
- `smooth` — False по умолчанию выбирает ближайший пиксель, true — билинейную выборку. Растровые заливки MovieClip сохраняют собственное сглаживание.

## Результат и ошибки

Без возвращаемого значения при успехе. Вырожденная матрица или пустое пересечение назначения не выполняют запись. FlashVM подготавливает исходный растр до смешивания, даже при рисовании bitmap в себя. Для MovieClip нужен растеризатор.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Перенесите красный растр на один пиксель по каждой оси с помощью аффинной матрицы. В Output появится `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var move = flash.geom.Matrix(1, 0, 0, 1, 1, 1);
target.draw(source, move);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [MovieClip.snapshotBitmap](MovieClip.snapshotBitmap.md) · [MovieClip.blendMode](MovieClip.blendMode.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DRAW.md) · [Реализация](../../../flashVM/src/standard/bitmap_draw.cpp#L266) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#draw%28%29)
