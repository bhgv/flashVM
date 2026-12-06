# MovieClip.beginBitmapFill

[English](../en/MovieClip.beginBitmapFill.md)

Заполняет следующую фигуру живой текстурой BitmapData. Пиксели выбираются из координат текстуры по заданному преобразованию.

## Синтаксис

```actionscript
clip.beginBitmapFill(bitmap:BitmapData, [matrix:Matrix], [repeat:Boolean = true], [smoothing:Boolean = false]):Void
```

## Параметры

- `bitmap` — BitmapData с пикселями. Последующие правки видны в контурах с этой текстурой.
- `matrix` — Необязательная аффинная матрица преобразования пикселей bitmap в фигуру. По умолчанию единичная. Матрица копируется.
- `repeat` — При true по умолчанию текстура повторяется. False продолжает крайние пиксели.
- `smoothing` — При false по умолчанию выбирается ближайший пиксель. True включает билинейную интерполяцию.

## Результат и ошибки

Без возвращаемого значения. Вырожденная или недопустимая матрица отклоняется до смены стиля. Завершённые контуры сохраняют текстуру. Очистите или отсоедините клип, чтобы убрать использующую её геометрию.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. В FlashVM с растеризацией снимите плитку размером 8 пикселей и залейте ею прямоугольник шириной 40 пикселей. В Output появится `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var swatch = _root.createEmptyMovieClip("swatch", 11);
swatch.beginFill(3434393);
swatch.moveTo(0, 0);
swatch.lineTo(8, 0);
swatch.lineTo(8, 8);
swatch.lineTo(0, 8);
swatch.endFill();
var tile = swatch.snapshotBitmap(8, 8, 1, 1, 0, 0);
swatch.removeMovieClip();
clip.beginBitmapFill(tile);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.endFill](MovieClip.endFill.md) · [MovieClip.clear](MovieClip.clear.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_BITMAP_FILL.md) · [Реализация](../../../flashVM/src/standard/bitmap_fill.cpp#L81) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#beginBitmapFill%28%29)
