# MovieClip.curveTo

[English](../en/MovieClip.curveTo.md)

Добавляет квадратичную кривую Безье от позиции пера с одной управляющей точкой.

## Синтаксис

```actionscript
clip.curveTo(controlX:Number, controlY:Number, anchorX:Number, anchorY:Number):Void
```

## Параметры

- `controlX, controlY` — Управляющая точка квадратичной кривой в локальных пикселях. Удаление её от хорды усиливает изгиб.
- `anchorX, anchorY` — Конечная точка в локальных пикселях клипа.

## Результат и ошибки

Без возвращаемого значения. Перо переходит в конечную точку. Управляющая точка задаёт изгиб и может лежать вне кривой.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Начните двухпиксельную обводку в (10, 8). Проверьте правую границу геометрии без припуска на обводку. В Output появится `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(2, 3434393);
clip.moveTo(10, 8);
clip.curveTo(30, 30, 50, 8);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.moveTo](MovieClip.moveTo.md) · [MovieClip.cubicCurveTo](MovieClip.cubicCurveTo.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_commands.inc#L225) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#curveTo%28%29)
