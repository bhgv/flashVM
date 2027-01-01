# MovieClip.swapDepths

[English](../en/MovieClip.swapDepths.md)

Меняет порядок отрисовки соседних объектов. Перемещает клип на свободную глубину или меняет местами с объектом на занятой.

## Синтаксис

```actionscript
clip.swapDepths(target:Object):Void
```

## Параметры

- `target` — Целая глубина у родителя (от −16384 до 1048575) или другой клип того же родителя.

## Результат и ошибки

Без возвращаемого значения. Родитель и имена сохраняются. Оба объекта получают новые глубины. Чужой родитель или недопустимая глубина вызывают ошибку.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Создайте два соседних клипа и обменяйте их позиции. В журнале появится `11`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var upper = _root.createEmptyMovieClip("front", 11);
clip.swapDepths(upper);
trace(clip.getDepth());
```

[MovieClip](MovieClip.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Реализация](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L306) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#swapDepths%28%29)
