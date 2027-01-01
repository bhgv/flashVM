# MovieClip._yscale

[English](../en/MovieClip._yscale.md)

Масштаб вдоль локальной оси Y в процентах. Начальное значение — 100.

## Синтаксис

```actionscript
clip._yscale:Number
```

## Результат и ошибки

Задайте 50 для уменьшения вдвое. Отрицательный процент отражает по этой оси. Нулевой масштаб схлопывает ось и может вызвать ошибку обратного преобразования координат.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `50`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._yscale = 50;
trace(clip._yscale);
```

[MovieClip](MovieClip.md) · [MovieClip._xscale](MovieClip._xscale.md) · [MovieClip._height](MovieClip._height.md) · [MovieClip.transform](MovieClip.transform.md) · [Реализация](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_yscale)
