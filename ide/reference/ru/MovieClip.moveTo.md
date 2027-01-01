# MovieClip.moveTo

[English](../en/MovieClip.moveTo.md)

Ставит перо клипа в начало следующего контура.

## Синтаксис

```actionscript
clip.moveTo(x:Number, y:Number):Void
```

## Параметры

- `x, y` — Новая позиция пера в локальных пикселях.

## Результат и ошибки

Без возвращаемого значения. Сам перенос не добавляет нарисованный отрезок. Следующая линия или кривая начнётся из новой позиции.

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

[MovieClip](MovieClip.md) · [MovieClip.lineTo](MovieClip.lineTo.md) · [MovieClip.curveTo](MovieClip.curveTo.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [Реализация](../../../flashVM/src/standard/movieclip_pen_commands.inc#L209) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#moveTo%28%29)
