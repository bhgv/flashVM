# MovieClip.lineTo

[English](../en/MovieClip.lineTo.md)

Добавляет прямой отрезок от текущей позиции пера.

## Синтаксис

```actionscript
clip.lineTo(x:Number, y:Number):Void
```

## Параметры

- `x, y` — Конечная точка в локальных пикселях клипа.

## Результат и ошибки

Без возвращаемого значения. Перо остаётся в конце отрезка. Отрезок использует текущую обводку и входит в активный контур заливки.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Начните двухпиксельную обводку в (10, 8). Проверьте правую границу геометрии без припуска на обводку. В Output появится `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.lineStyle(2, 3434393);
clip.moveTo(10, 8);
clip.lineTo(50, 8);
var box = clip.getRect(clip);
trace(box.xMax);
```

[MovieClip](MovieClip.md) · [MovieClip.moveTo](MovieClip.moveTo.md) · [MovieClip.lineStyle](MovieClip.lineStyle.md) · [MovieClip.curveTo](MovieClip.curveTo.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_commands.inc#L217) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#lineTo%28%29)
