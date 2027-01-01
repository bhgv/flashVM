# MovieClip.getRect

[English](../en/MovieClip.getRect.md)

Вычисляет прямоугольник вдоль осей указанного клипа. Измеряет геометрию без расширения на толщину обводки.

## Синтаксис

```actionscript
clip.getRect([space:Object]):Object
```

## Параметры

- `space` — Клип, задающий систему координат. Если аргумент пропущен, FlashVM использует получателя.

## Результат и ошибки

Возвращает новый объект с `xMin`, `yMin`, `xMax` и `yMax` в пикселях. Пустая геометрия даёт нулевой размер. Обращение вырожденной матрицы другого клипа может завершиться ошибкой.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Нарисуйте прямоугольник и вычислите его локальную ширину по двум границам X. В Output появится `40`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var box = clip.getRect(clip);
trace(box.xMax - box.xMin);
```

[MovieClip](MovieClip.md) · [MovieClip.getBounds](MovieClip.getBounds.md) · [MovieClip._width](MovieClip._width.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [Реализация](../../../flashVM/src/standard/movieclip_sizing.inc#L141) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getRect%28%29)
