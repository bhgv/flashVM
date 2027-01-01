# MovieClip._x

[English](../en/MovieClip._x.md)

Положение начала клипа по горизонтали в пикселях в системе координат родителя. У нового клипа оно равно 0.

## Синтаксис

```actionscript
clip._x:Number
```

## Результат и ошибки

Задайте конечное число пикселей. Перенос сдвигает клип и его потомков.

## Доступность

Классический Flash Player 3+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `32`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._x = 32;
trace(clip._x);
```

[MovieClip](MovieClip.md) · [MovieClip._y](MovieClip._y.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip._width](MovieClip._width.md) · [Реализация](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_x)
