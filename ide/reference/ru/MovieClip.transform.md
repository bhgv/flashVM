# MovieClip.transform

[English](../en/MovieClip.transform.md)

Даёт доступ к аффинному и цветовому преобразованиям клипа. Локальная матрица позволяет переносить, поворачивать, масштабировать и скашивать экземпляр.

## Синтаксис

```actionscript
clip.transform:Transform
```

## Результат и ошибки

Измените матрицу и присвойте её обёртке для применения. Присваивание Transform другого клипа копирует его локальные преобразования и сохраняет родителя получателя. В руководстве описаны владение и проверка аргумента.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `24`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var tr = clip.transform;
var matrix = tr.matrix;
matrix.tx = 24;
tr.matrix = matrix;
trace(clip._x);
```

[MovieClip](MovieClip.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip._rotation](MovieClip._rotation.md) · [MovieClip.globalToLocal](MovieClip.globalToLocal.md) · [Руководство по реализации](../../../flashVM/doc/CLIP_COPY_TRANSFORM.md) · [Реализация](../../../flashVM/src/standard/movieclip_transform_entry.inc#L153) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#transform)
