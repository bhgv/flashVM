# MovieClip.lineGradientStyle

[English](../en/MovieClip.lineGradientStyle.md)

Задаёт градиент для текущей обводки. Сначала установите ширину через `lineStyle`.

## Синтаксис

```actionscript
clip.lineGradientStyle(fillType:String, colors:Array, alphas:Array, ratios:Array, matrix:Object, [spreadMethod:String = "pad"], [interpolationMethod:String = "rgb"], [focalPointRatio:Number = 0]):Void
```

## Параметры

- `fillType` — `linear` вдоль оси матрицы градиента или `radial` от центра или фокуса.
- `colors` — Массив цветов `0xRRGGBB`, по одному на точку. FlashVM поддерживает до 15 упорядоченных точек.
- `alphas` — Столько же значений непрозрачности от 0 до 100 процентов, сколько цветов.
- `ratios` — Массив упорядоченных положений от 0 до 255. Значения 0 и 255 — края градиента. Длина совпадает с `colors`.
- `matrix` — Переводит координаты градиента в локальные пиксели клипа. Передайте Matrix или объект `matrixType = "box"` с полями `x`, `y`, `w`, `h`, задаваемыми в пикселях, и поворотом `r` в радианах.
- `spreadMethod` — Необязательное `pad` (по умолчанию) продолжает крайние цвета, `reflect` отражает градиент, `repeat` повторяет его.
- `interpolationMethod` — Необязательное `rgb` (по умолчанию) интерполирует закодированные компоненты RGB, `linearRGB` работает в линейном свете.
- `focalPointRatio` — Необязательная позиция фокуса радиального градиента, по умолчанию 0. FlashVM принимает конечные значения строго между −1 и 1.

## Результат и ошибки

Без возвращаемого значения. Точки градиента и матрица копируются. Некорректные массивы и матрицы сохраняют предыдущий стиль. Неподдерживаемые режимы дают ошибку. Отключённая обводка остаётся выключенной.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Нарисуйте линию с обводкой от синего к жёлтому. В Output появится `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var matrix = [];
matrix.matrixType = "box";
matrix.x = 0;
matrix.y = 0;
matrix.w = 40;
matrix.h = 20;
matrix.r = 0;
clip.lineStyle(6);
clip.lineGradientStyle("linear", [3434393, 16760149], [100, 100], [0, 255], matrix);
clip.moveTo(0, 10);
clip.lineTo(40, 10);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.beginGradientFill](MovieClip.beginGradientFill.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [Геометрия фокуса](../../../flashVM/doc/FOCAL_GRADIENTS.ru.md) · [Руководство по реализации](../../../flashVM/doc/GRADIENT_STROKES.ru.md) · [Реализация](../../../flashVM/src/standard/gradient_begin.cpp#L519) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#lineGradientStyle%28%29)
