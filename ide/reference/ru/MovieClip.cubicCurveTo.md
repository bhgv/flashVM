# MovieClip.cubicCurveTo

[English](../en/MovieClip.cubicCurveTo.md)

Добавляет кубическую кривую Безье. Две управляющие точки позволяют независимо задать касательные в начале и конце.

## Синтаксис

```actionscript
clip.cubicCurveTo(control1X:Number, control1Y:Number, control2X:Number, control2Y:Number, anchorX:Number, anchorY:Number):Void
```

## Параметры

- `control1X, control1Y` — Первая управляющая точка в локальных пикселях задаёт начальную касательную.
- `control2X, control2Y` — Вторая управляющая точка в локальных пикселях задаёт конечную касательную.
- `anchorX, anchorY` — Конечная точка в локальных пикселях клипа.

## Результат и ошибки

Без возвращаемого значения. Перо переходит в конечную точку. Новый сегмент сохраняет текущие стили обводки и заливки.

## Доступность

Расширение AVM1 FlashVM · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Начните двухпиксельную обводку в (10, 8). Проверьте правую границу геометрии без припуска на обводку. В Output появится `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(2, 3434393);
clip.moveTo(10, 8);
clip.cubicCurveTo(10, 28, 50, 28, 50, 8);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.curveTo](MovieClip.curveTo.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [Руководство по реализации](../../../flashVM/doc/ROUND_CURVE_BOUNDS.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_commands.inc#L233)
