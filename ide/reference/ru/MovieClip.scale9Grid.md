# MovieClip.scale9Grid

[English](../en/MovieClip.scale9Grid.md)

Задаёт центр девятисегментной сетки в локальных пикселях. При масштабировании размер распределяется по центру и боковым полосам, углы сохраняют размер, пока хватает места.

## Синтаксис

```actionscript
clip.scale9Grid:Rectangle
```

## Результат и ошибки

Присвойте прямоугольник с числовыми `x`, `y`, `width`, `height`. FlashVM копирует его. Чтение даёт новый Rectangle или null. Значение null сбрасывает сетку экземпляра. Для отрисовки сегментов используется растровая композиция.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `28`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var grid = [];
grid.x = 6;
grid.y = 6;
grid.width = 28;
grid.height = 8;
clip.scale9Grid = grid;
clip._xscale = 200;
var center = clip.scale9Grid;
trace(center.width);
```

[MovieClip](MovieClip.md) · [MovieClip._xscale](MovieClip._xscale.md) · [MovieClip._yscale](MovieClip._yscale.md) · [MovieClip.transform](MovieClip.transform.md) · [Руководство по реализации](../../../flashVM/doc/SWF_BUTTON_GRID.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_prototype_entry.inc#L77) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#scale9Grid)
